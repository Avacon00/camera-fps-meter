// Bewertung relativ zum Soll: Ampel mit Haltezeit, Hinweistext-Art, Standardraten.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>

#include "frame_meter.hpp"

namespace cfm {

enum class Level {
	Unknown, // Messung läuft noch
	Good,    // grün: neu >= 95 % des Soll
	Warn,    // gelb: neu >= 75 %
	Bad,     // rot: darunter
	NoSignal,
	Unsure, // neu nicht sicher bestimmbar
};

// Rohe Einstufung ohne Haltezeit. target_fps <= 0 ergibt Unknown.
Level classify(const Snapshot &s, int target_fps);

// Lässt eine neue Stufe erst gelten, wenn sie hold_ns lang anliegt (kein Flackern an der Grenze).
// Der erste echte Wert (nach Unknown) gilt sofort.
class LevelHold {
public:
	explicit LevelHold(int64_t hold_ns = 1000000000) : hold_ns_(hold_ns) {}
	Level update(int64_t now_ns, Level raw);
	Level shown() const { return shown_; }
	void reset();

private:
	int64_t hold_ns_;
	Level shown_ = Level::Unknown;
	Level pending_ = Level::Unknown;
	int64_t pending_since_ = 0;
};

enum class HintKind {
	Measuring,
	NoSignal,
	AllGood,
	ExposureTooLong, // Vermutung: Kamera belichtet zu lange; a = geliefert FPS, b = dazu passende Belichtung in ms
	RepeatedFrames,  // Quelle wiederholt Bilder; a = geliefert, b = neu
	Unsure,
};

struct Hint {
	HintKind kind = HintKind::Measuring;
	double a = 0.0;
	double b = 0.0;
};

Hint make_hint(const Snapshot &s, int target_fps, Level level);

// Passt eine (manuell eingestellte) Belichtungszeit zur Soll-Bildrate? Ein Bild darf höchstens einen Takt lang
// belichtet werden (1000 / Soll ms); etwas Toleranz für Rundung. exposure_ms <= 0 oder target <= 0: Unknown.
enum class ExposureFit { Unknown, Fits, TooLong };
ExposureFit exposure_fit(double exposure_ms, int target_fps);

// Nächste übliche Bildrate (24, 25, 30, 48, 50, 60, 100, 120) zu einem gemessenen Wert.
int nearest_standard_fps(double fps);

} // namespace cfm
