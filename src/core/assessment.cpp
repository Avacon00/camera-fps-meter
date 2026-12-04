// SPDX-License-Identifier: GPL-2.0-or-later
#include "assessment.hpp"

#include <cmath>

namespace cfm {

Level classify(const Snapshot &s, int target_fps)
{
	if (s.signal_lost)
		return Level::NoSignal;
	if (target_fps <= 0 || s.warming_up || s.status == NewStatus::Learning)
		return Level::Unknown;
	if (s.status == NewStatus::Unsure || s.status == NewStatus::Quiet)
		return Level::Unsure;
	const double ratio = s.new_fps / static_cast<double>(target_fps);
	if (ratio >= 0.95)
		return Level::Good;
	if (ratio >= 0.75)
		return Level::Warn;
	return Level::Bad;
}

Level LevelHold::update(int64_t now_ns, Level raw)
{
	if (shown_ == Level::Unknown) {
		shown_ = raw;
		pending_ = raw;
		return shown_;
	}
	if (raw == shown_) {
		pending_ = raw;
		return shown_;
	}
	if (raw != pending_) {
		pending_ = raw;
		pending_since_ = now_ns;
	}
	if (now_ns - pending_since_ >= hold_ns_)
		shown_ = pending_;
	return shown_;
}

void LevelHold::reset()
{
	shown_ = pending_ = Level::Unknown;
	pending_since_ = 0;
}

Hint make_hint(const Snapshot &s, int target_fps, Level level)
{
	Hint h;
	switch (level) {
	case Level::Unknown:
		h.kind = HintKind::Measuring;
		break;
	case Level::NoSignal:
		h.kind = HintKind::NoSignal;
		break;
	case Level::Good:
		h.kind = HintKind::AllGood;
		break;
	case Level::Unsure:
		h.kind = HintKind::Unsure;
		break;
	case Level::Warn:
	case Level::Bad:
		h.a = s.delivered_fps;
		if (s.delivered_fps >= 0.9 * target_fps && s.new_fps < 0.9 * s.delivered_fps) {
			h.kind = HintKind::RepeatedFrames;
			h.b = s.new_fps;
		} else {
			h.kind = HintKind::ExposureTooLong;
			h.b = s.delivered_fps > 0.0 ? 1000.0 / s.delivered_fps : 0.0;
		}
		break;
	}
	return h;
}

int nearest_standard_fps(double fps)
{
	static const int kRates[] = {24, 25, 30, 48, 50, 60, 100, 120};
	int best = kRates[0];
	double best_ratio = 1e9;
	for (int r : kRates) {
		const double ratio = std::fabs(std::log(fps / r));
		if (ratio < best_ratio) {
			best_ratio = ratio;
			best = r;
		}
	}
	return best;
}

} // namespace cfm

namespace cfm {
ExposureFit exposure_fit(double exposure_ms, int target_fps)
{
	if (exposure_ms <= 0.0 || target_fps <= 0)
		return ExposureFit::Unknown;
	return exposure_ms > 1000.0 / target_fps * 1.02 ? ExposureFit::TooLong : ExposureFit::Fits;
}
} // namespace cfm
