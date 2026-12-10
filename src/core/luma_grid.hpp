// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace cfm {

constexpr size_t kGridW = 96;
constexpr size_t kGridH = 54;

// Wo steht die Helligkeit in der ersten Ebene eines Bildes?
enum class LumaLayout {
	Unsupported,
	Plane8,      // ein Byte je Bildpunkt (I420, NV12, I422, I444, Y800 ...)
	PackedEven,  // Helligkeit an geraden Bytes (YUY2, YVYU)
	PackedOdd,   // Helligkeit an ungeraden Bytes (UYVY)
	Plane16Hi,   // 16 Bit je Bildpunkt, Wert oben (P010, P210, P216)
	Plane16Lo10, // 16 Bit je Bildpunkt, 10 Bit unten (I010, I210)
	Pixel4Green, // 4 Byte je Bildpunkt, Grün an Byte 1 (BGRA, BGRX, RGBA)
};

struct LumaGrid {
	std::array<uint8_t, kGridW * kGridH> v{};
};

// Entnimmt ein festes Raster einzelner Bildpunkte (nicht gemittelt) aus der ersten Ebene.
// Liest nur Bytes innerhalb von width/height/linesize. Gibt false zurück bei unbrauchbaren Angaben.
bool sample_grid(const uint8_t *data, size_t linesize, uint32_t width, uint32_t height, LumaLayout layout,
		 LumaGrid &out);

// Mittlerer absoluter Unterschied je Rasterpunkt (0 = identisch).
double mean_abs_diff(const LumaGrid &a, const LumaGrid &b);

} // namespace cfm
