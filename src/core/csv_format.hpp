// Zeilenformat der Diagnose-Aufzeichnung (CSV, Semikolon, Dezimalpunkt, unabhängig von der Spracheinstellung).
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>
#include <string>

#include "frame_meter.hpp"

namespace cfm {

// Eine Zeile je angekommenem Bild.
std::string frame_csv_header();
// interval_ms und diff: negativ = unbekannt (leeres Feld).
std::string frame_csv_row(uint64_t index, double time_s, double interval_ms, double diff, const std::string &format,
			  uint32_t width, uint32_t height);

// Eine Zeile je Sekunde.
std::string second_csv_header();
std::string second_csv_row(int second, const Snapshot &s, const std::string &format);

const char *status_id(NewStatus s); // "lernt", "keine_wiederholungen", "getrennt", "unsicher", "ruhig"

// Dateiname ohne Sonderzeichen, z. B. "Videoaufnahmegerät (V4L2)" -> "Videoaufnahmeger_t__V4L2_".
std::string safe_file_part(const std::string &name);

} // namespace cfm
