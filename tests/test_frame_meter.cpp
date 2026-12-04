// SPDX-License-Identifier: GPL-2.0-or-later
#include <algorithm>
#include <vector>

#include "doctest.h"
#include "frame_meter.hpp"
#include "test_helpers.hpp"

using namespace cfm;

namespace {
// Füllt den Messer mit Bildern von t0 bis t1 im festen Abstand; gibt die Zeit des letzten Bildes zurück.
int64_t feed(FrameMeter &m, int64_t t0, int64_t t1, double fps, Lcg &rng, double lo = 2.0, double hi = 5.0)
{
	const int64_t step = static_cast<int64_t>(1e9 / fps);
	int64_t t = t0;
	for (; t <= t1; t += step)
		m.add_frame(t, rng.between(lo, hi));
	return t - step;
}
} // namespace

TEST_CASE("regelmäßige 60 FPS werden als 60 gemessen")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, sec(3), 60, r);
	Snapshot s = m.snapshot(last);
	CHECK_FALSE(s.signal_lost);
	CHECK_FALSE(s.warming_up);
	CHECK(s.delivered_fps == doctest::Approx(60).epsilon(0.02));
	CHECK(s.max_gap_ms < 20.0);
}

TEST_CASE("zu Beginn ist die Messung als 'warming_up' markiert, aber schon brauchbar")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, ms(500), 60, r);
	Snapshot s = m.snapshot(last);
	CHECK(s.warming_up);
	CHECK(s.delivered_fps == doctest::Approx(60).epsilon(0.03));
}

TEST_CASE("kein Bild seit einer Sekunde heißt kein Signal")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, sec(2), 60, r);
	CHECK_FALSE(m.snapshot(last + ms(500)).signal_lost);
	Snapshot s = m.snapshot(last + ms(1500));
	CHECK(s.signal_lost);
	CHECK(s.delivered_fps == 0.0);
}

TEST_CASE("eine Lücke erscheint als größter Bildabstand")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, sec(2), 60, r);
	m.add_frame(last + ms(120), 3.0);
	Snapshot s = m.snapshot(last + ms(120));
	CHECK(s.max_gap_ms == doctest::Approx(120.0).epsilon(0.01));
}

TEST_CASE("Rate fällt von 60 auf 30: nach einer Sekunde ist die Anzeige angekommen")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, sec(5), 60, r);
	last = feed(m, last + ms(33), sec(6.5), 30, r);
	CHECK(m.snapshot(last).delivered_fps == doctest::Approx(30).epsilon(0.07));
}

TEST_CASE("jedes zweite Bild eine Wiederholung: neu ist 30, geliefert 60")
{
	FrameMeter m;
	Lcg r;
	const int64_t step = static_cast<int64_t>(1e9 / 60);
	int64_t t = 0;
	for (int i = 0; t <= sec(6); i++, t += step)
		m.add_frame(t, i % 2 ? r.between(0.1, 0.3) : r.between(3.0, 6.0));
	Snapshot s = m.snapshot(t - step);
	CHECK(s.delivered_fps == doctest::Approx(60).epsilon(0.03));
	CHECK(s.status == NewStatus::Separated);
	CHECK(s.new_fps == doctest::Approx(30).epsilon(0.1));
}

TEST_CASE("24 neue Bilder in einem 60er Signal (abwechselnd 2 und 3 gleiche Bilder)")
{
	FrameMeter m;
	Lcg r;
	const int64_t step = static_cast<int64_t>(1e9 / 60);
	int64_t t = 0;
	int run = 0, left = 0; // left = noch folgende Wiederholungen
	for (; t <= sec(8); t += step) {
		if (left == 0) {
			m.add_frame(t, r.between(3.0, 6.0));
			left = (run++ % 2) ? 2 : 1; // 2 gleiche, dann 3 gleiche Bilder
		} else {
			m.add_frame(t, r.between(0.1, 0.3));
			left--;
		}
	}
	Snapshot s = m.snapshot(t - step);
	CHECK(s.delivered_fps == doctest::Approx(60).epsilon(0.03));
	CHECK(s.status == NewStatus::Separated);
	CHECK(s.new_fps == doctest::Approx(24).epsilon(0.1));
}

TEST_CASE("völlig identische Bilder zählen als Wiederholung, auch ohne zweite Gruppe")
{
	FrameMeter m;
	Lcg r;
	const int64_t step = static_cast<int64_t>(1e9 / 60);
	int64_t t = 0;
	for (int i = 0; t <= sec(6); i++, t += step)
		m.add_frame(t, i % 2 ? 0.0 : r.between(2.0, 5.0));
	Snapshot s = m.snapshot(t - step);
	CHECK(s.status == NewStatus::NoRepeats);
	CHECK(s.new_fps == doctest::Approx(30).epsilon(0.1));
}

TEST_CASE("ruhiges Bild ohne Gruppen wird nicht geraten, sondern als unsicher gemeldet")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, sec(6), 60, r, 0.1, 0.4);
	Snapshot s = m.snapshot(last);
	CHECK(s.status == NewStatus::Quiet);
	CHECK(s.new_fps_low < s.new_fps_high);
}

TEST_CASE("am Anfang ist die Erkennung im Lernzustand")
{
	FrameMeter m;
	Lcg r;
	int64_t last = feed(m, 0, ms(200), 60, r);
	CHECK(m.snapshot(last).status == NewStatus::Learning);
}

TEST_CASE("Zeit rückwärts setzt den Messer zurück")
{
	FrameMeter m;
	Lcg r;
	feed(m, sec(10), sec(12), 60, r);
	m.add_frame(sec(1), 3.0);
	Snapshot s = m.snapshot(sec(1));
	CHECK(s.frames_in_window == 1);
}

TEST_CASE("Zeitstempel, die stehen bleiben, lassen den Speicher nicht wachsen")
{
	FrameMeter m;
	for (int i = 0; i < 50000; i++)
		m.add_frame(0, 3.0);
	CHECK(m.stored_frames() <= 8192);
}

TEST_CASE("Bildabstände 24 und 28 ms im Wechsel: die Anzeige springt nicht zwischen ganzen Zahlen")
{
	FrameMeter m;
	int64_t t = 0;
	std::vector<double> seen;
	for (int i = 0; t < sec(6); i++) {
		m.add_frame(t, 3.0 + (i % 3));
		t += (i % 2) ? ms(28) : ms(24);
		if (t > sec(3) && i % 7 == 0)
			seen.push_back(m.snapshot(t - ms(5)).delivered_fps);
	}
	REQUIRE(seen.size() > 10);
	double lo = seen[0], hi = seen[0];
	for (double v : seen) {
		lo = std::min(lo, v);
		hi = std::max(hi, v);
	}
	CHECK(hi - lo < 0.6);
	CHECK(lo > 38.0);
	CHECK(hi < 39.0); // 1000 / 26 ms = 38,46
}

TEST_CASE("kurzer Schub, dann Stille: die Rate wird nicht aus dem Schub hochgerechnet")
{
	FrameMeter m;
	Lcg r;
	feed(m, 0, sec(5), 60, r);
	int64_t t = sec(5);
	for (int i = 0; i < 6; i++, t += ms(16.7))
		m.add_frame(t, 3.0);
	Snapshot s = m.snapshot(t + ms(900));
	CHECK(s.delivered_fps < 15.0);
}
