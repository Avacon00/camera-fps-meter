// SPDX-License-Identifier: GPL-2.0-or-later
#include "frame_meter.hpp"

#include <algorithm>
#include <vector>

namespace cfm {

FrameMeter::FrameMeter(MeterConfig config) : cfg_(config) {}

void FrameMeter::reset()
{
	frames_.clear();
	added_ = 0;
	separation_valid_ = false;
	separation_ = Separation();
	diff_count_ = 0;
	quiet_ = false;
}

void FrameMeter::add_frame(int64_t t_ns, double diff)
{
	if (!frames_.empty() && t_ns < frames_.back().t_ns)
		reset(); // Zeit lief rückwärts: neu beginnen statt falsch rechnen
	frames_.push_back({t_ns, diff});
	added_++;
	while (!frames_.empty() && (t_ns - frames_.front().t_ns > cfg_.history_ns || frames_.size() > cfg_.max_frames))
		frames_.pop_front();
}

void FrameMeter::update_separation()
{
	// Grenze höchstens alle 30 neuen Bilder neu berechnen (Sortieren kostet).
	if (separation_valid_ && added_ - separation_at_ < 30)
		return;
	std::vector<double> diffs;
	diffs.reserve(frames_.size());
	for (const Frame &f : frames_)
		if (f.diff >= 0.0)
			diffs.push_back(f.diff);
	diff_count_ = diffs.size();
	separation_ = diff_count_ >= cfg_.min_diffs ? find_separation(diffs, cfg_.noise_limit) : Separation();
	quiet_ = false;
	if (diff_count_ >= cfg_.min_diffs && !separation_.found) {
		std::vector<double> sorted(diffs);
		std::sort(sorted.begin(), sorted.end());
		quiet_ = quantile_sorted(sorted, 0.95) < cfg_.noise_limit;
	}
	separation_at_ = added_;
	separation_valid_ = true;
}

std::vector<FrameMeter::Slot> FrameMeter::strip(int64_t now_ns, size_t slots)
{
	std::vector<Slot> out(slots, Slot::Gap);
	if (slots == 0 || frames_.empty())
		return out;
	update_separation();
	const bool have_groups = diff_count_ >= cfg_.min_diffs;
	const double slot_ns = static_cast<double>(cfg_.window_ns) / static_cast<double>(slots);
	const int64_t start = now_ns - cfg_.window_ns;
	for (const Frame &f : frames_) {
		if (f.t_ns <= start || f.t_ns > now_ns)
			continue;
		size_t i = static_cast<size_t>(static_cast<double>(f.t_ns - start) / slot_ns);
		if (i >= slots)
			i = slots - 1;
		Slot kind;
		if (f.diff < 0.0 || !have_groups) {
			kind = f.diff == 0.0 ? Slot::Repeat : Slot::New; // unbekannt (kein Vergleich) zählt als neu
		} else if (separation_.found && !separation_.confident) {
			kind = Slot::Unknown;
		} else if (separation_.found) {
			kind = f.diff > separation_.threshold ? Slot::New : Slot::Repeat;
		} else if (quiet_) {
			kind = Slot::Unknown;
		} else {
			kind = f.diff > 0.0 ? Slot::New : Slot::Repeat;
		}
		// Mehrere Bilder im selben Takt: neu schlägt Wiederholung schlägt unbekannt
		if (out[i] == Slot::Gap || (kind == Slot::New && out[i] != Slot::New) ||
		    (kind == Slot::Repeat && out[i] == Slot::Unknown))
			out[i] = kind;
	}
	return out;
}

Snapshot FrameMeter::snapshot(int64_t now_ns)
{
	Snapshot s;
	if (frames_.empty())
		return s;
	const int64_t last = frames_.back().t_ns;
	const int64_t first = frames_.front().t_ns;
	s.signal_lost = now_ns - last > cfg_.lost_ns;
	if (s.signal_lost)
		return s;

	update_separation();

	const int64_t start = now_ns - cfg_.window_ns;
	int total = 0, nonzero = 0, above_threshold = 0, above_noise = 0;
	int64_t prev = -1, max_gap = 0, oldest = 0, newest = 0;
	for (const Frame &f : frames_) {
		if (f.t_ns <= start || f.t_ns > now_ns)
			continue;
		if (total == 0)
			oldest = f.t_ns;
		newest = f.t_ns;
		total++;
		bool unknown = f.diff < 0.0;
		if (unknown || f.diff > 0.0)
			nonzero++;
		if (unknown || (separation_.found && f.diff > separation_.threshold))
			above_threshold++;
		if (unknown || f.diff > cfg_.noise_limit)
			above_noise++;
		if (prev >= 0)
			max_gap = std::max(max_gap, f.t_ns - prev);
		prev = f.t_ns;
	}
	s.frames_in_window = total;
	if (total == 0)
		return s;
	max_gap = std::max(max_gap, now_ns - newest);
	s.max_gap_ms = static_cast<double>(max_gap) / 1e6;

	s.warming_up = now_ns - first < cfg_.window_ns;
	if (!s.warming_up) {
		s.delivered_fps = total * 1e9 / static_cast<double>(cfg_.window_ns);
		// Zählen im Fenster springt in ganzen Bildern (40, 41, 40 ...). Sind Anfang und Ende des Fensters
		// von Bildern gedeckt, ist der mittlere Bildabstand genauer und ruhiger. Bei Lücken bleibt es beim Zählen.
		if (total >= 3) {
			const double interval = static_cast<double>(newest - oldest) / (total - 1);
			const bool covered = static_cast<double>(oldest - start) <= 2.0 * interval &&
					     static_cast<double>(now_ns - newest) <= 2.0 * interval;
			if (covered && interval > 0.0)
				s.delivered_fps = 1e9 / interval;
		}
	} else if (total >= 2 && newest > oldest) {
		s.delivered_fps = (total - 1) * 1e9 / static_cast<double>(newest - oldest);
	}

	const double per_frame = s.delivered_fps / total;
	if (diff_count_ < cfg_.min_diffs) {
		s.status = NewStatus::Learning;
		s.new_fps = s.new_fps_low = s.new_fps_high = nonzero * per_frame;
	} else if (separation_.found && separation_.confident) {
		s.status = NewStatus::Separated;
		s.new_fps = s.new_fps_low = s.new_fps_high = above_threshold * per_frame;
	} else if (separation_.found) {
		s.status = NewStatus::Unsure;
		s.new_fps_low = above_threshold * per_frame;
		s.new_fps_high = nonzero * per_frame;
		s.new_fps = (s.new_fps_low + s.new_fps_high) / 2;
	} else if (quiet_) {
		s.status = NewStatus::Quiet;
		s.new_fps_low = above_noise * per_frame;
		s.new_fps_high = nonzero * per_frame;
		s.new_fps = (s.new_fps_low + s.new_fps_high) / 2;
	} else {
		s.status = NewStatus::NoRepeats;
		s.new_fps = s.new_fps_low = s.new_fps_high = nonzero * per_frame;
	}
	return s;
}

} // namespace cfm
