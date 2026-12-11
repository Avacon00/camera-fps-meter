// Camera FPS Meter - Messkern (reines C++, ohne OBS-Abhängigkeit)
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <vector>

namespace cfm {

// Ergebnis der Suche nach zwei Gruppen von Bildunterschieden:
// "Wiederholung" (klein) und "neu" (groß).
struct Separation {
	bool found = false;     // zwei getrennte Gruppen gefunden
	bool confident = false; // Lücke groß und untere Gruppe unter dem Rauschen
	double threshold = 0.0; // Grenze zwischen den Gruppen (nur wenn found)
};

// Wert an Position q (0..1) einer aufsteigend sortierten, nicht leeren Liste.
double quantile_sorted(const std::vector<double> &sorted, double q);

// Sucht eine Trennschwelle zwischen Wiederholungen und neuen Bildern.
// diffs: mittlere Helligkeitsunterschiede zum jeweils vorherigen Bild.
// noise_limit: Unterschiede darüber gelten nie sicher als Wiederholung.
Separation find_separation(const std::vector<double> &diffs, double noise_limit = 0.5);

} // namespace cfm
