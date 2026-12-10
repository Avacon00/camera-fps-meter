// SPDX-License-Identifier: GPL-2.0-or-later
#include <vector>

#include "doctest.h"
#include "luma_grid.hpp"

using namespace cfm;

namespace {
// Bild mit Zeilenpuffer (linesize > Breite) und Verlauf aus Position.
std::vector<uint8_t> make_plane8(uint32_t w, uint32_t h, size_t linesize)
{
	std::vector<uint8_t> img(linesize * h, 0xEE); // Rand voller Füllwerte
	for (uint32_t y = 0; y < h; y++)
		for (uint32_t x = 0; x < w; x++)
			img[y * linesize + x] = static_cast<uint8_t>((x + y) % 200);
	return img;
}
} // namespace

TEST_CASE("Raster aus 8-Bit-Ebene: gleiches Bild gleicher Wert, Zeilenpuffer wird beachtet")
{
	auto a = make_plane8(1920, 1080, 2048), b = make_plane8(1920, 1080, 1984);
	LumaGrid ga, gb;
	REQUIRE(sample_grid(a.data(), 2048, 1920, 1080, LumaLayout::Plane8, ga));
	REQUIRE(sample_grid(b.data(), 1984, 1920, 1080, LumaLayout::Plane8, gb));
	CHECK(ga.v == gb.v);
	CHECK(mean_abs_diff(ga, gb) == 0.0);
}

TEST_CASE("verändertes Bild ergibt Unterschied größer 0")
{
	auto a = make_plane8(1280, 720, 1280);
	LumaGrid ga, gb;
	sample_grid(a.data(), 1280, 1280, 720, LumaLayout::Plane8, ga);
	for (auto &px : a)
		px = static_cast<uint8_t>(px + 10);
	sample_grid(a.data(), 1280, 1280, 720, LumaLayout::Plane8, gb);
	CHECK(mean_abs_diff(ga, gb) == doctest::Approx(10.0).epsilon(0.01));
}

TEST_CASE("YUY2 liest gerade, UYVY ungerade Bytes")
{
	const uint32_t w = 320, h = 180;
	std::vector<uint8_t> img(w * 2 * h);
	for (size_t i = 0; i < img.size(); i++)
		img[i] = (i % 2 == 0) ? 100 : 200;
	LumaGrid g;
	REQUIRE(sample_grid(img.data(), w * 2, w, h, LumaLayout::PackedEven, g));
	CHECK(g.v[0] == 100);
	REQUIRE(sample_grid(img.data(), w * 2, w, h, LumaLayout::PackedOdd, g));
	CHECK(g.v[0] == 200);
}

TEST_CASE("10-Bit-Formate werden auf 8 Bit gebracht")
{
	const uint32_t w = 192, h = 108;
	std::vector<uint8_t> img(w * 2 * h);
	for (size_t i = 0; i < img.size(); i += 2) { // 16-Bit-Wert 0x4000 (P010: oben) = 64
		img[i] = 0x00;
		img[i + 1] = 0x40;
	}
	LumaGrid g;
	REQUIRE(sample_grid(img.data(), w * 2, w, h, LumaLayout::Plane16Hi, g));
	CHECK(g.v[0] == 0x40);
	for (size_t i = 0; i < img.size(); i += 2) { // 10-Bit-Wert 512 (I010) = 128
		img[i] = 0x00;
		img[i + 1] = 0x02;
	}
	REQUIRE(sample_grid(img.data(), w * 2, w, h, LumaLayout::Plane16Lo10, g));
	CHECK(g.v[0] == 128);
}

TEST_CASE("BGRA nutzt Grün")
{
	const uint32_t w = 192, h = 108;
	std::vector<uint8_t> img(w * 4 * h, 0);
	for (size_t i = 0; i < img.size(); i += 4)
		img[i + 1] = 77;
	LumaGrid g;
	REQUIRE(sample_grid(img.data(), w * 4, w, h, LumaLayout::Pixel4Green, g));
	CHECK(g.v[10] == 77);
}

TEST_CASE("unbrauchbare Angaben werden abgelehnt, nichts wird gelesen")
{
	std::vector<uint8_t> img(100);
	LumaGrid g;
	CHECK_FALSE(sample_grid(nullptr, 100, 1920, 1080, LumaLayout::Plane8, g));
	CHECK_FALSE(sample_grid(img.data(), 100, 1920, 1080, LumaLayout::Unsupported, g));
	CHECK_FALSE(sample_grid(img.data(), 100, 50, 50, LumaLayout::Plane8, g));      // Bild kleiner als Raster
	CHECK_FALSE(sample_grid(img.data(), 1000, 1920, 1080, LumaLayout::Plane8, g)); // Zeile kürzer als Breite
}
