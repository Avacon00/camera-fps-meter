// SPDX-License-Identifier: GPL-2.0-or-later
#include "meter_registry.hpp"

#include <algorithm>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#endif

#include "csv_format.hpp"

namespace {
// Öffnet Dateien mit UTF-8-Pfad (unter Windows über die Wide-Variante).
FILE *os_fopen(const char *path, const char *mode)
{
#ifdef _WIN32
	wchar_t wp[1024], wm[8];
	if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1024) || !MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 8))
		return nullptr;
	return _wfopen(wp, wm);
#else
	return fopen(path, mode);
#endif
}
std::mutex g_lock;
std::vector<SharedMeterPtr> g_meters;
} // namespace

void registry_add(const SharedMeterPtr &m)
{
	std::lock_guard<std::mutex> g(g_lock);
	g_meters.push_back(m);
}

void registry_remove(const SharedMeterPtr &m)
{
	std::lock_guard<std::mutex> g(g_lock);
	g_meters.erase(std::remove(g_meters.begin(), g_meters.end(), m), g_meters.end());
}

std::vector<SharedMeterPtr> registry_list()
{
	std::lock_guard<std::mutex> g(g_lock);
	return g_meters;
}

Recording::~Recording()
{
	if (frames)
		fclose(frames);
	if (seconds)
		fclose(seconds);
}

bool SharedMeter::start_recording(const std::string &dir)
{
	if (recording())
		return true;
	char stamp[32];
	const time_t now = time(nullptr);
	struct tm tmv;
#ifdef _WIN32
	localtime_s(&tmv, &now);
#else
	localtime_r(&now, &tmv);
#endif
	strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tmv);
	const std::string base = dir + "/" + cfm::safe_file_part(name) + "-" + stamp;
	rec.frames_path = base + "-frames.csv";
	rec.seconds_path = base + "-seconds.csv";
	rec.frames = os_fopen(rec.frames_path.c_str(), "w");
	rec.seconds = os_fopen(rec.seconds_path.c_str(), "w");
	if (!rec.frames || !rec.seconds) {
		stop_recording();
		return false;
	}
	const std::string h1 = cfm::frame_csv_header(), h2 = cfm::second_csv_header();
	fputs(h1.c_str(), rec.frames);
	fputs(h2.c_str(), rec.seconds);
	rec.t0 = -1;
	rec.prev_t = -1;
	rec.count = 0;
	rec.second = 0;
	return true;
}

void SharedMeter::stop_recording()
{
	if (rec.frames)
		fclose(rec.frames);
	if (rec.seconds)
		fclose(rec.seconds);
	rec.frames = rec.seconds = nullptr;
}

void SharedMeter::record_frame(int64_t t_ns, double diff, const std::string &format, uint32_t w, uint32_t h)
{
	if (!rec.frames)
		return;
	if (rec.t0 < 0)
		rec.t0 = t_ns;
	const double interval_ms = rec.prev_t < 0 ? -1.0 : static_cast<double>(t_ns - rec.prev_t) / 1e6;
	const std::string row = cfm::frame_csv_row(rec.count++, static_cast<double>(t_ns - rec.t0) / 1e9, interval_ms,
						   diff, format, w, h);
	fputs(row.c_str(), rec.frames);
	rec.prev_t = t_ns;
}

void SharedMeter::record_second(const cfm::Snapshot &s, const std::string &format)
{
	if (!rec.seconds)
		return;
	const std::string row = cfm::second_csv_row(rec.second++, s, format);
	fputs(row.c_str(), rec.seconds);
	fflush(rec.seconds);
	if (rec.frames)
		fflush(rec.frames);
}
