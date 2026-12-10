// Async-Videofilter: misst Ankunft und Inhalt jedes Kamerabildes, verändert das Bild nicht.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "frame_filter.h"

#include <obs-module.h>
#include <util/platform.h>
#include <plugin-support.h>

#include <memory>
#include <mutex>
#include <string>

#include "frame_meter.hpp"
#include "luma_grid.hpp"
#include "meter_registry.hpp"

namespace {

constexpr const char *kFilterId = "camera_fps_meter_filter";
constexpr const char *kLogSetting = "log_enabled";
constexpr const char *kTargetSetting = "target_fps";
constexpr const char *kMeasureSetting = "measure_enabled";
constexpr uint64_t kLogIntervalNs = 1000000000ull;

struct FilterData {
	obs_source_t *context = nullptr;
	SharedMeterPtr shared = std::make_shared<SharedMeter>(); // Ankunftszeit (os_gettime_ns); auch vom Dock gelesen
	cfm::FrameMeter stamp; // Zeitstempel der Quelle, nur zum Vergleich (geschützt durch shared->lock)
	cfm::LumaGrid prev, cur;
	bool have_prev = false;
	enum video_format prev_format = VIDEO_FORMAT_NONE;
	uint32_t prev_w = 0, prev_h = 0;
	uint64_t last_stamp = 0;
	bool stamp_ok = true;
	bool log_enabled = true;
	bool was_measuring = true;
	uint64_t next_log_ns = 0;
	uint64_t measure_ns_total = 0, measure_frames = 0;
};

cfm::LumaLayout layout_for(enum video_format f)
{
	switch (f) {
	case VIDEO_FORMAT_I420:
	case VIDEO_FORMAT_NV12:
	case VIDEO_FORMAT_Y800:
	case VIDEO_FORMAT_I444:
	case VIDEO_FORMAT_I422:
	case VIDEO_FORMAT_I40A:
	case VIDEO_FORMAT_I42A:
	case VIDEO_FORMAT_YUVA:
		return cfm::LumaLayout::Plane8;
	case VIDEO_FORMAT_YUY2:
	case VIDEO_FORMAT_YVYU:
		return cfm::LumaLayout::PackedEven;
	case VIDEO_FORMAT_UYVY:
		return cfm::LumaLayout::PackedOdd;
	case VIDEO_FORMAT_P010:
	case VIDEO_FORMAT_P216:
	case VIDEO_FORMAT_P416:
		return cfm::LumaLayout::Plane16Hi;
	case VIDEO_FORMAT_I010:
	case VIDEO_FORMAT_I210:
		return cfm::LumaLayout::Plane16Lo10;
	case VIDEO_FORMAT_BGRA:
	case VIDEO_FORMAT_BGRX:
	case VIDEO_FORMAT_RGBA:
		return cfm::LumaLayout::Pixel4Green;
	default:
		return cfm::LumaLayout::Unsupported;
	}
}

const char *format_name(enum video_format f)
{
	switch (f) {
	case VIDEO_FORMAT_I420:
		return "I420";
	case VIDEO_FORMAT_NV12:
		return "NV12";
	case VIDEO_FORMAT_YVYU:
		return "YVYU";
	case VIDEO_FORMAT_YUY2:
		return "YUY2";
	case VIDEO_FORMAT_UYVY:
		return "UYVY";
	case VIDEO_FORMAT_RGBA:
		return "RGBA";
	case VIDEO_FORMAT_BGRA:
		return "BGRA";
	case VIDEO_FORMAT_BGRX:
		return "BGRX";
	case VIDEO_FORMAT_Y800:
		return "Y800";
	case VIDEO_FORMAT_I444:
		return "I444";
	case VIDEO_FORMAT_BGR3:
		return "BGR3";
	case VIDEO_FORMAT_I422:
		return "I422";
	case VIDEO_FORMAT_I010:
		return "I010";
	case VIDEO_FORMAT_P010:
		return "P010";
	case VIDEO_FORMAT_I210:
		return "I210";
	default:
		return "other";
	}
}

const char *status_name(cfm::NewStatus s)
{
	switch (s) {
	case cfm::NewStatus::Learning:
		return "learning";
	case cfm::NewStatus::NoRepeats:
		return "no repeats";
	case cfm::NewStatus::Separated:
		return "separated";
	case cfm::NewStatus::Unsure:
		return "unsure";
	case cfm::NewStatus::Quiet:
		return "unsure (still image)";
	}
	return "?";
}

const char *filter_get_name(void *)
{
	return obs_module_text("FilterName");
}

void filter_update(void *data, obs_data_t *settings)
{
	auto *d = static_cast<FilterData *>(data);
	std::lock_guard<std::mutex> g(d->shared->lock);
	d->log_enabled = obs_data_get_bool(settings, kLogSetting);
	d->shared->target_fps = static_cast<int>(obs_data_get_int(settings, kTargetSetting));
	const bool on = obs_data_get_bool(settings, kMeasureSetting);
	d->shared->measuring = on;
	if (!on)
		d->shared->stop_recording();
}

void *filter_create(obs_data_t *settings, obs_source_t *source)
{
	auto *d = new FilterData();
	d->context = source;
	filter_update(d, settings);
	// Das Dock ändert das Soll; der Filter speichert es in seinen Einstellungen (bleibt über OBS-Neustarts erhalten).
	std::shared_ptr<obs_weak_source_t> weak(obs_source_get_weak_source(source), obs_weak_source_release);
	d->shared->persist_target = [weak](int fps) {
		obs_source_t *src = obs_weak_source_get_source(weak.get());
		if (!src)
			return;
		obs_data_t *st = obs_source_get_settings(src);
		obs_data_set_int(st, kTargetSetting, fps);
		obs_source_update(src, st);
		obs_data_release(st);
		obs_source_release(src);
	};
	d->shared->persist_measuring = [weak](bool on) {
		obs_source_t *src = obs_weak_source_get_source(weak.get());
		if (!src)
			return;
		obs_data_t *st = obs_source_get_settings(src);
		obs_data_set_bool(st, kMeasureSetting, on);
		obs_source_update(src, st);
		obs_data_release(st);
		obs_source_release(src);
	};
	registry_add(d->shared);
	obs_log(LOG_INFO, "Filter angelegt");
	return d;
}

void filter_destroy(void *data)
{
	auto *d = static_cast<FilterData *>(data);
	registry_remove(d->shared);
	{
		std::lock_guard<std::mutex> g(d->shared->lock);
		d->shared->stop_recording();
		d->shared->persist_target = nullptr;
		d->shared->persist_measuring = nullptr;
	}
	delete d;
	obs_log(LOG_INFO, "Filter entfernt");
}

void filter_defaults(obs_data_t *settings)
{
	obs_data_set_default_bool(settings, kLogSetting, true);
	obs_data_set_default_int(settings, kTargetSetting, 0);
	obs_data_set_default_bool(settings, kMeasureSetting, true);
}

obs_properties_t *filter_properties(void *)
{
	obs_properties_t *props = obs_properties_create();
	obs_property_t *p = obs_properties_add_list(props, kTargetSetting, obs_module_text("TargetOption"),
						    OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("TargetAuto"), 0);
	for (int fps : {24, 25, 30, 48, 50, 60, 120})
		obs_property_list_add_int(p, std::to_string(fps).c_str(), fps);
	obs_properties_add_bool(props, kMeasureSetting, obs_module_text("MeasureOption"));
	obs_properties_add_bool(props, kLogSetting, obs_module_text("LogOption"));
	return props;
}

struct obs_source_frame *filter_video(void *data, struct obs_source_frame *frame)
{
	auto *d = static_cast<FilterData *>(data);
	if (!frame)
		return frame;

	// Ausgeschaltet (Knopf im Dock oder Filtereinstellung): nichts messen, nichts anfassen.
	if (!d->shared->measuring) {
		d->was_measuring = false;
		d->have_prev = false;
		return frame;
	}
	if (!d->was_measuring) {
		// Wieder eingeschaltet: alte Werte verwerfen, sonst zählt die Pause als Lücke.
		std::lock_guard<std::mutex> g(d->shared->lock);
		d->shared->meter = cfm::FrameMeter();
		d->stamp = cfm::FrameMeter();
		d->was_measuring = true;
	}

	const uint64_t t0 = os_gettime_ns();

	// Raster entnehmen und mit dem vorherigen Bild vergleichen. Das Bild selbst wird nicht verändert.
	double diff = -1.0;
	const cfm::LumaLayout layout = layout_for(frame->format);
	if (layout != cfm::LumaLayout::Unsupported &&
	    cfm::sample_grid(frame->data[0], frame->linesize[0], frame->width, frame->height, layout, d->cur)) {
		const bool same = d->have_prev && d->prev_format == frame->format && d->prev_w == frame->width &&
				  d->prev_h == frame->height;
		if (same)
			diff = cfm::mean_abs_diff(d->cur, d->prev);
		d->prev = d->cur;
		d->have_prev = true;
		d->prev_format = frame->format;
		d->prev_w = frame->width;
		d->prev_h = frame->height;
	} else {
		d->have_prev = false;
	}

	const uint64_t t1 = os_gettime_ns();

	std::lock_guard<std::mutex> g(d->shared->lock);
	d->shared->meter.add_frame(static_cast<int64_t>(t0), diff);
	if (d->shared->format != format_name(frame->format))
		d->shared->format = format_name(frame->format);
	if (d->shared->recording())
		d->shared->record_frame(static_cast<int64_t>(t0), diff, format_name(frame->format), frame->width,
					frame->height);
	// Zeitstempel der Quelle nur nutzen, solange sie vorhanden sind und steigen.
	if (frame->timestamp == 0 || frame->timestamp < d->last_stamp)
		d->stamp_ok = false;
	if (d->stamp_ok)
		d->stamp.add_frame(static_cast<int64_t>(frame->timestamp), -1.0);
	d->last_stamp = frame->timestamp;
	d->measure_ns_total += t1 - t0;
	d->measure_frames++;

	if (t0 >= d->next_log_ns) {
		d->next_log_ns = t0 + kLogIntervalNs;
		// Name der Quelle für das Dock auffrischen (Umbenennen kommt so an)
		if (obs_source_t *parent = obs_filter_get_parent(d->context)) {
			const char *n = obs_source_get_name(parent);
			d->shared->name = n ? n : "";
			obs_data_t *ps = obs_source_get_settings(parent);
			// V4L2-Quelle (Linux): device_id, DirectShow-Quelle (Windows): video_device_id
			const char *dev = ps ? obs_data_get_string(ps, "device_id") : nullptr;
			if (ps && (!dev || !*dev))
				dev = obs_data_get_string(ps, "video_device_id");
			d->shared->device = dev ? dev : "";
			obs_data_release(ps);
		}
		const cfm::Snapshot a = d->shared->meter.snapshot(static_cast<int64_t>(t0));
		if (d->shared->recording())
			d->shared->record_second(a, format_name(frame->format));
		if (d->log_enabled) {
			char stamp_text[48] = "unavailable";
			if (d->stamp_ok) {
				const cfm::Snapshot s = d->stamp.snapshot(static_cast<int64_t>(frame->timestamp));
				snprintf(stamp_text, sizeof stamp_text, "%.1f", s.delivered_fps);
			}
			char neu[64];
			if (a.status == cfm::NewStatus::Unsure || a.status == cfm::NewStatus::Quiet)
				snprintf(neu, sizeof neu, "%.1f to %.1f", a.new_fps_low, a.new_fps_high);
			else
				snprintf(neu, sizeof neu, "%.1f", a.new_fps);
			const double avg_us = d->measure_frames ? static_cast<double>(d->measure_ns_total) / 1e3 /
									  static_cast<double>(d->measure_frames)
								: 0.0;
			obs_log(LOG_INFO,
				"[%s] delivered %.1f (source timestamp: %s) | new %s [%s] | largest gap %.0f ms | %s %ux%u | measuring time %.0f us per frame%s",
				d->shared->name.c_str(), a.delivered_fps, stamp_text, neu, status_name(a.status),
				a.max_gap_ms, format_name(frame->format), frame->width, frame->height, avg_us,
				a.warming_up ? " | still collecting" : "");
		}
		d->measure_ns_total = 0;
		d->measure_frames = 0;
	}
	return frame;
}

} // namespace

void camera_fps_filter_register(void)
{
	struct obs_source_info info = {};
	info.id = kFilterId;
	info.type = OBS_SOURCE_TYPE_FILTER;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC;
	info.get_name = filter_get_name;
	info.create = filter_create;
	info.destroy = filter_destroy;
	info.update = filter_update;
	info.get_defaults = filter_defaults;
	info.get_properties = filter_properties;
	info.filter_video = filter_video;
	obs_register_source(&info);
}
