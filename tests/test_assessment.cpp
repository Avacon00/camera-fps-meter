// SPDX-License-Identifier: GPL-2.0-or-later
#include "assessment.hpp"
#include "doctest.h"
#include "frame_meter.hpp"
#include "test_helpers.hpp"

using namespace cfm;

namespace {
Snapshot snap(double delivered, double fresh, NewStatus st = NewStatus::NoRepeats)
{
	Snapshot s;
	s.signal_lost = false;
	s.warming_up = false;
	s.delivered_fps = delivered;
	s.new_fps = s.new_fps_low = s.new_fps_high = fresh;
	s.status = st;
	return s;
}
} // namespace

TEST_CASE("Ampel: grün ab 95 %, gelb ab 75 %, darunter rot (Soll 60)")
{
	CHECK(classify(snap(60, 60), 60) == Level::Good);
	CHECK(classify(snap(57, 57), 60) == Level::Good); // genau 95 %
	CHECK(classify(snap(56.9, 56.9), 60) == Level::Warn);
	CHECK(classify(snap(45, 45), 60) == Level::Warn); // genau 75 %
	CHECK(classify(snap(44.9, 44.9), 60) == Level::Bad);
	CHECK(classify(snap(40, 40), 60) == Level::Bad);
	CHECK(classify(snap(30, 30), 30) == Level::Good);
}

TEST_CASE("Ampel: Sonderzustände")
{
	Snapshot lost;
	CHECK(classify(lost, 60) == Level::NoSignal);
	Snapshot warm = snap(60, 60);
	warm.warming_up = true;
	CHECK(classify(warm, 60) == Level::Unknown);
	CHECK(classify(snap(60, 60, NewStatus::Learning), 60) == Level::Unknown);
	CHECK(classify(snap(60, 30, NewStatus::Unsure), 60) == Level::Unsure);
	CHECK(classify(snap(60, 30, NewStatus::Quiet), 60) == Level::Unsure);
	CHECK(classify(snap(60, 60), 0) == Level::Unknown);
}

TEST_CASE("Haltezeit: die Farbe wechselt erst nach einer Sekunde, der erste Wert gilt sofort")
{
	LevelHold h;
	CHECK(h.update(sec(0), Level::Good) == Level::Good); // sofort
	CHECK(h.update(sec(1), Level::Bad) == Level::Good);   // Wechsel beginnt
	CHECK(h.update(sec(1.5), Level::Bad) == Level::Good);
	CHECK(h.update(sec(2.0), Level::Bad) == Level::Bad);  // eine Sekunde angelegen
}

TEST_CASE("Haltezeit: kurzes Flackern ändert nichts")
{
	LevelHold h;
	h.update(sec(0), Level::Good);
	h.update(sec(1.0), Level::Warn);
	h.update(sec(1.4), Level::Good); // zurück, Wechsel verworfen
	CHECK(h.update(sec(2.5), Level::Good) == Level::Good);
	h.update(sec(3.0), Level::Warn);
	CHECK(h.update(sec(3.5), Level::Bad) == Level::Good); // anderer Zielwert startet neu
	CHECK(h.update(sec(4.4), Level::Bad) == Level::Good);
	CHECK(h.update(sec(4.5), Level::Bad) == Level::Bad);
}

TEST_CASE("Hinweise")
{
	Hint h = make_hint(snap(40, 40), 60, Level::Bad);
	CHECK(h.kind == HintKind::ExposureTooLong);
	CHECK(h.b == doctest::Approx(25.0));
	h = make_hint(snap(60, 30, NewStatus::Separated), 60, Level::Bad);
	CHECK(h.kind == HintKind::RepeatedFrames);
	CHECK(h.a == doctest::Approx(60.0));
	CHECK(h.b == doctest::Approx(30.0));
	CHECK(make_hint(snap(60, 60), 60, Level::Good).kind == HintKind::AllGood);
	CHECK(make_hint(snap(60, 60), 60, Level::Unsure).kind == HintKind::Unsure);
	CHECK(make_hint(Snapshot(), 60, Level::NoSignal).kind == HintKind::NoSignal);
	CHECK(make_hint(Snapshot(), 60, Level::Unknown).kind == HintKind::Measuring);
}

TEST_CASE("nächste übliche Bildrate")
{
	CHECK(nearest_standard_fps(59.4) == 60);
	CHECK(nearest_standard_fps(40.7) == 48);
	CHECK(nearest_standard_fps(29.9) == 30);
	CHECK(nearest_standard_fps(24.2) == 24);
	CHECK(nearest_standard_fps(49.0) == 50);
	CHECK(nearest_standard_fps(119) == 120);
}

TEST_CASE("Streifen der letzten Sekunde")
{
	using Slot = FrameMeter::Slot;
	auto count = [](const std::vector<Slot> &v, Slot k) {
		int n = 0;
		for (Slot s : v)
			n += s == k;
		return n;
	};
	{ // 60 FPS, alles neu
		FrameMeter m;
		Lcg r;
		int64_t t = 0, step = static_cast<int64_t>(1e9 / 60);
		for (; t <= sec(5); t += step)
			m.add_frame(t, r.between(2, 5));
		auto v = m.strip(t - step);
		REQUIRE(v.size() == 60);
		CHECK(count(v, Slot::New) >= 58);
		CHECK(count(v, Slot::Gap) <= 2);
	}
	{ // 30 FPS im 60er Takt: etwa jeder zweite Takt ist leer
		FrameMeter m;
		Lcg r;
		int64_t t = 0, step = static_cast<int64_t>(1e9 / 30);
		for (; t <= sec(5); t += step)
			m.add_frame(t, r.between(2, 5));
		auto v = m.strip(t - step);
		CHECK(count(v, Slot::New) >= 28);
		CHECK(count(v, Slot::New) <= 32);
		CHECK(count(v, Slot::Gap) >= 28);
	}
	{ // jedes zweite Bild eine Wiederholung
		FrameMeter m;
		Lcg r;
		int64_t t = 0, step = static_cast<int64_t>(1e9 / 60);
		for (int i = 0; t <= sec(6); i++, t += step)
			m.add_frame(t, i % 2 ? r.between(0.1, 0.3) : r.between(3.0, 6.0));
		auto v = m.strip(t - step);
		CHECK(count(v, Slot::New) >= 28);
		CHECK(count(v, Slot::Repeat) >= 28);
	}
	{ // ruhiges Bild: unbekannt statt geraten
		FrameMeter m;
		Lcg r;
		int64_t t = 0, step = static_cast<int64_t>(1e9 / 60);
		for (; t <= sec(6); t += step)
			m.add_frame(t, r.between(0.1, 0.4));
		auto v = m.strip(t - step);
		CHECK(count(v, Slot::Unknown) >= 55);
	}
}

TEST_CASE("exposure_fit: Belichtung gegen Takt des Soll")
{
	using cfm::ExposureFit;
	CHECK(cfm::exposure_fit(23.8, 60) == ExposureFit::TooLong);
	CHECK(cfm::exposure_fit(14.9, 60) == ExposureFit::Fits);
	CHECK(cfm::exposure_fit(16.7, 60) == ExposureFit::Fits); // genau ein Takt
	CHECK(cfm::exposure_fit(23.8, 30) == ExposureFit::Fits); // bei 30 reicht ein Takt von 33 ms
	CHECK(cfm::exposure_fit(0.0, 60) == ExposureFit::Unknown);
	CHECK(cfm::exposure_fit(10.0, 0) == ExposureFit::Unknown);
}
