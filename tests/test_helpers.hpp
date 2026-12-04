// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>

// Kleiner fester Zufallsgenerator, damit Tests überall gleich laufen.
struct Lcg {
	uint32_t s = 12345;
	double next() // 0..1
	{
		s = s * 1664525u + 1013904223u;
		return static_cast<double>(s >> 8) / 16777216.0;
	}
	double between(double a, double b) { return a + (b - a) * next(); }
};

constexpr int64_t ms(double v)
{
	return static_cast<int64_t>(v * 1e6);
}
constexpr int64_t sec(double v)
{
	return static_cast<int64_t>(v * 1e9);
}
