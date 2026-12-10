// Gemeinsamer Zustand zwischen Filter (Messen) und Dock (Anzeigen).
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "frame_meter.hpp"

// CSV-Diagnose-Aufzeichnung. Alle Funktionen verlangen, dass der Aufrufer SharedMeter::lock hält.
struct Recording {
	FILE *frames = nullptr;
	FILE *seconds = nullptr;
	int64_t t0 = -1;
	int64_t prev_t = -1;
	uint64_t count = 0;
	int second = 0;
	std::string frames_path;
	std::string seconds_path;
	~Recording();
};

struct SharedMeter {
	std::mutex lock; // schützt alles in dieser Struktur
	cfm::FrameMeter meter;
	std::string name;                  // Name der Quelle, auf der der Filter liegt
	std::string format;                // zuletzt gesehenes Pixelformat, z. B. "I422"
	std::string device;                // V4L2-Gerät der Quelle (z. B. /dev/video0), leer wenn unbekannt
	std::atomic<bool> measuring{true}; // false: Filter macht nichts (Notausschalter im Dock)
	std::function<void(bool)> persist_measuring;
	int target_fps = 0;                      // Soll; 0 = automatisch (Ausgaberate von OBS)
	std::function<void(int)> persist_target; // vom Filter gesetzt: schreibt das Soll in die Filtereinstellungen
	Recording rec;

	bool recording() const { return rec.frames != nullptr; }
	// Legt zwei Dateien in dir an (…-bilder.csv, …-sekunden.csv). Gibt false bei Fehler zurück.
	bool start_recording(const std::string &dir);
	void stop_recording();
	void record_frame(int64_t t_ns, double diff, const std::string &format, uint32_t w, uint32_t h);
	void record_second(const cfm::Snapshot &s, const std::string &format);
};

using SharedMeterPtr = std::shared_ptr<SharedMeter>;

void registry_add(const SharedMeterPtr &m);
void registry_remove(const SharedMeterPtr &m);
std::vector<SharedMeterPtr> registry_list();
