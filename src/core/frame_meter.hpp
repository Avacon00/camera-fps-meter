// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

#include "separation.hpp"

namespace cfm {

struct MeterConfig {
	int64_t window_ns = 1000000000;   // Fenster für die Anzeige (Rate = Bilder pro Fenster)
	int64_t history_ns = 10000000000; // Verlauf, aus dem die Grenze zwischen neu und Wiederholung gelernt wird
	int64_t lost_ns = 1000000000;     // so lange kein Bild = "kein Signal"
	double noise_limit = 0.5;         // siehe find_separation
	size_t min_diffs = 30;            // so viele Vergleiche braucht die Erkennung mindestens
	size_t max_frames = 8192;         // Obergrenze gespeicherter Bilder (Schutz bei kaputten Zeitstempeln)
};

enum class NewStatus {
	Learning,   // zu wenige Daten; neu = alle Bilder mit Unterschied > 0
	NoRepeats,  // keine zweite Gruppe gefunden; nur völlig identische Bilder zählen als Wiederholung
	Separated,  // Wiederholungen sicher getrennt
	Unsure,     // zwei Gruppen, aber nicht sicher trennbar: new_fps_low .. new_fps_high
	Quiet,      // keine Gruppen, Unterschiede nahe am Rauschen (ruhiges Bild?): new_fps_low .. new_fps_high
};

struct Snapshot {
	bool signal_lost = true;  // seit lost_ns kein Bild
	bool warming_up = true;   // weniger als ein Fenster Daten
	double delivered_fps = 0; // angekommene Bilder pro Sekunde
	NewStatus status = NewStatus::Learning;
	double new_fps = 0;       // Bilder mit neuem Inhalt (bei Unsure/Quiet: Mitte)
	double new_fps_low = 0;
	double new_fps_high = 0;
	double max_gap_ms = 0;    // größter Bildabstand im Fenster (inkl. Zeit seit dem letzten Bild)
	int frames_in_window = 0;
};

// Sammelt Ankunftszeit und Bildunterschied je Bild und liefert Anzeigewerte.
// Nicht thread-sicher: Aufrufer sperrt selbst.
class FrameMeter {
public:
	explicit FrameMeter(MeterConfig config = MeterConfig());

	// t_ns: Zeit der Ankunft (aufsteigend). diff: mittlerer Helligkeitsunterschied zum
	// vorherigen Bild, oder negativ, wenn unbekannt (erstes Bild, Formatwechsel).
	void add_frame(int64_t t_ns, double diff);
	Snapshot snapshot(int64_t now_ns);
	size_t stored_frames() const { return frames_.size(); }

	// Streifen der letzten Sekunde: ein Eintrag je Takt (slots Stück, ältester zuerst).
	enum class Slot : uint8_t { Gap, New, Repeat, Unknown };
	std::vector<Slot> strip(int64_t now_ns, size_t slots = 60);
	void reset();

private:
	struct Frame {
		int64_t t_ns;
		double diff; // < 0 = unbekannt
	};

	MeterConfig cfg_;
	std::deque<Frame> frames_;
	uint64_t added_ = 0;
	uint64_t separation_at_ = 0;
	bool separation_valid_ = false;
	Separation separation_;
	size_t diff_count_ = 0;
	bool quiet_ = false;

	void update_separation();
};

} // namespace cfm
