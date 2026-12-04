// Prüfung gegen die echten Aufnahmen vom 4. Dezember 2026 (EMEET S600L, MJPEG 1080p60).
// SPDX-License-Identifier: GPL-2.0-or-later
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "frame_meter.hpp"
#include "test_helpers.hpp"

using namespace cfm;

namespace {
struct Row {
	int64_t t_ns;
	double diff;
};

std::vector<Row> load(const std::string &name)
{
	std::ifstream in(std::string(CFM_TEST_DATA_DIR) + "/" + name);
	REQUIRE_MESSAGE(in.good(), "Datei fehlt: " << name);
	std::vector<Row> rows;
	std::string line;
	std::getline(in, line); // Kopfzeile
	while (std::getline(in, line)) {
		std::vector<std::string> f;
		std::stringstream ss(line);
		std::string cell;
		while (std::getline(ss, cell, ';'))
			f.push_back(cell);
		// bild;zeit_s;byte_gleich;unterschied;als_wiederholung_gezaehlt
		if (f.size() < 4)
			continue;
		rows.push_back({sec(std::stod(f[1])), f[3].empty() ? -1.0 : std::stod(f[3])});
	}
	return rows;
}

// Spielt die Aufnahme ab und misst zu den angegebenen Zeitpunkten.
std::vector<Snapshot> replay(const std::vector<Row> &rows, const std::vector<double> &checkpoints_s)
{
	FrameMeter m;
	std::vector<Snapshot> out;
	size_t next = 0;
	for (const Row &r : rows) {
		while (next < checkpoints_s.size() && sec(checkpoints_s[next]) < r.t_ns)
			out.push_back(m.snapshot(sec(checkpoints_s[next++])));
		m.add_frame(r.t_ns, r.diff);
	}
	while (next < checkpoints_s.size())
		out.push_back(m.snapshot(sec(checkpoints_s[next++])));
	return out;
}
} // namespace

TEST_CASE("hell: erst etwa 40 FPS, nach dem Sprung etwa 60")
{
	auto rows = load("kameratest_hell.csv");
	REQUIRE(rows.size() == 1018);
	auto s = replay(rows, {3.0, 6.0, 8.0, 11.5, 14.0, 18.0});
	CHECK(s[0].delivered_fps == doctest::Approx(40.5).epsilon(0.05));
	CHECK(s[1].delivered_fps == doctest::Approx(40.5).epsilon(0.05));
	CHECK(s[2].delivered_fps == doctest::Approx(40.5).epsilon(0.05));
	// Sprung bei etwa Sekunde 9: zweieinhalb Sekunden später ist die Anzeige bei 60
	CHECK(s[3].delivered_fps == doctest::Approx(60.5).epsilon(0.04));
	CHECK(s[4].delivered_fps == doctest::Approx(60.5).epsilon(0.04));
	CHECK(s[5].delivered_fps == doctest::Approx(60.5).epsilon(0.04));
}

TEST_CASE("dunkel: stabil etwa 40 FPS")
{
	auto rows = load("kameratest_dunkel.csv");
	REQUIRE(rows.size() == 798);
	auto s = replay(rows, {6.0, 10.0, 14.0, 18.0});
	for (const Snapshot &x : s) {
		CHECK(x.delivered_fps == doctest::Approx(40.5).epsilon(0.05));
		CHECK_FALSE(x.signal_lost);
	}
}

TEST_CASE("beide Aufnahmen: die Kamera wiederholt keine Bilder, neu ist gleich geliefert")
{
	for (const char *name : {"kameratest_hell.csv", "kameratest_dunkel.csv"}) {
		auto rows = load(name);
		auto s = replay(rows, {10.0, 15.0, 18.0});
		for (const Snapshot &x : s) {
			INFO(name);
			CHECK(x.status == NewStatus::NoRepeats);
			CHECK(x.new_fps == doctest::Approx(x.delivered_fps).epsilon(0.001));
		}
	}
}

TEST_CASE("dunkel: der Einbruch in Sekunde 2 und 3 zeigt sich als niedrigere Rate und größerer Abstand")
{
	auto rows = load("kameratest_dunkel.csv");
	auto s = replay(rows, {3.0, 4.0, 12.0});
	CHECK(s[0].delivered_fps == doctest::Approx(31).epsilon(0.04)); // Kameratest: 31 in Sekunde 2
	CHECK(s[1].delivered_fps == doctest::Approx(35).epsilon(0.04)); // Kameratest: 35 in Sekunde 3
	CHECK(s[0].max_gap_ms >= 35.0);
	CHECK(s[2].max_gap_ms < 30.0);
}
