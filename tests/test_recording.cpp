// SPDX-License-Identifier: GPL-2.0-or-later
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "doctest.h"
#include "meter_registry.hpp"
#include "test_helpers.hpp"

namespace fs = std::filesystem;

namespace {
std::vector<std::string> lines_of(const std::string &path)
{
	std::ifstream in(path);
	std::vector<std::string> v;
	std::string l;
	while (std::getline(in, l))
		v.push_back(l);
	return v;
}
} // namespace

TEST_CASE("Aufzeichnung schreibt Bild- und Sekundendatei")
{
	const fs::path dir = fs::temp_directory_path() / "cfm_test_recording";
	fs::remove_all(dir);
	fs::create_directories(dir);

	SharedMeter m;
	m.name = "Videoaufnahmegerät (V4L2)";
	CHECK_FALSE(m.recording());
	REQUIRE(m.start_recording(dir.string()));
	CHECK(m.recording());

	m.record_frame(sec(10.0), -1.0, "I422", 1920, 1080);
	m.record_frame(sec(10.0) + ms(16.667), 2.5, "I422", 1920, 1080);
	m.record_frame(sec(10.0) + ms(50.0), 3.0, "I422", 1920, 1080);
	cfm::Snapshot s;
	s.delivered_fps = 40.0;
	s.new_fps = s.new_fps_low = s.new_fps_high = 40.0;
	s.status = cfm::NewStatus::NoRepeats;
	s.warming_up = false;
	m.record_second(s, "I422");
	const std::string fpath = m.rec.frames_path, spath = m.rec.seconds_path;
	m.stop_recording();
	CHECK_FALSE(m.recording());

	auto f = lines_of(fpath), sl = lines_of(spath);
	REQUIRE(f.size() == 4);
	CHECK(f[0] == "bild;zeit_s;abstand_ms;unterschied;format;breite;hoehe");
	CHECK(f[1] == "0;0.000000;;;I422;1920;1080");
	CHECK(f[2] == "1;0.016667;16.667;2.50000;I422;1920;1080");
	CHECK(f[3] == "2;0.050000;33.333;3.00000;I422;1920;1080");
	REQUIRE(sl.size() == 2);
	CHECK(sl[1].rfind("0;40.0;40.0;40.0;40.0;keine_wiederholungen;", 0) == 0);
	CHECK(fpath.find("Videoaufnahmeger__t__V4L2_-") != std::string::npos);

	fs::remove_all(dir);
}

TEST_CASE("Aufzeichnung in nicht vorhandenem Ordner schlägt sauber fehl")
{
	SharedMeter m;
	m.name = "x";
	CHECK_FALSE(m.start_recording("/nicht/vorhanden/cfm"));
	CHECK_FALSE(m.recording());
}

TEST_CASE("ohne Aufzeichnung passiert beim Schreiben nichts")
{
	SharedMeter m;
	m.record_frame(1, 1.0, "I422", 1, 1);
	m.record_second(cfm::Snapshot(), "I422");
	CHECK_FALSE(m.recording());
}
