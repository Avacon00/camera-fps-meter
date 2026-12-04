// SPDX-License-Identifier: GPL-2.0-or-later
#include "csv_format.hpp"
#include "doctest.h"

using namespace cfm;

TEST_CASE("Bildzeile: Semikolon, Dezimalpunkt, leere Felder für Unbekanntes")
{
	CHECK(frame_csv_row(5, 0.083333, 16.667, 2.5, "I422", 1920, 1080) == "5;0.083333;16.667;2.50000;I422;1920;1080\n");
	CHECK(frame_csv_row(0, 0.0, -1.0, -1.0, "I422", 1920, 1080) == "0;0.000000;;;I422;1920;1080\n");
}

TEST_CASE("Kopfzeile passt zur Spaltenzahl der Zeilen")
{
	auto count = [](const std::string &s) {
		int n = 0;
		for (char c : s)
			n += c == ';';
		return n;
	};
	CHECK(count(frame_csv_header()) == count(frame_csv_row(1, 1, 1, 1, "x", 1, 1)));
	Snapshot s;
	CHECK(count(second_csv_header()) == count(second_csv_row(1, s, "x")));
}

TEST_CASE("Sekundenzeile")
{
	Snapshot s;
	s.delivered_fps = 40.0;
	s.new_fps = s.new_fps_low = s.new_fps_high = 40.0;
	s.status = NewStatus::NoRepeats;
	s.max_gap_ms = 33.4;
	s.warming_up = false;
	CHECK(second_csv_row(7, s, "I422") == "7;40.0;40.0;40.0;40.0;keine_wiederholungen;33.4;I422;0\n");
}

TEST_CASE("Semikolon und Zeilenumbruch im Formatnamen zerstören die Tabelle nicht")
{
	CHECK(frame_csv_row(1, 1, 1, 1, "a;b\nc", 1, 1) == "1;1.000000;1.000;1.00000;a b c;1;1\n");
}

TEST_CASE("Dateinamen werden bereinigt")
{
	CHECK(safe_file_part("Videoaufnahmegerät (V4L2)") == "Videoaufnahmeger__t__V4L2_");
	CHECK(safe_file_part("") == "kamera");
	CHECK(safe_file_part("../../etc") == "______etc");
}
