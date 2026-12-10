// SPDX-License-Identifier: GPL-2.0-or-later
#include "luma_grid.hpp"

namespace cfm {

bool sample_grid(const uint8_t *data, size_t linesize, uint32_t width, uint32_t height, LumaLayout layout,
		 LumaGrid &out)
{
	if (!data || layout == LumaLayout::Unsupported || width < kGridW || height < kGridH)
		return false;

	size_t bytes_per_px = 1;
	switch (layout) {
	case LumaLayout::Plane8:
		bytes_per_px = 1;
		break;
	case LumaLayout::PackedEven:
	case LumaLayout::PackedOdd:
	case LumaLayout::Plane16Hi:
	case LumaLayout::Plane16Lo10:
		bytes_per_px = 2;
		break;
	case LumaLayout::Pixel4Green:
		bytes_per_px = 4;
		break;
	case LumaLayout::Unsupported:
		return false;
	}
	if (linesize < static_cast<size_t>(width) * bytes_per_px)
		return false;

	for (size_t gy = 0; gy < kGridH; gy++) {
		const size_t y = (gy * 2 + 1) * height / (kGridH * 2);
		const uint8_t *row = data + y * linesize;
		for (size_t gx = 0; gx < kGridW; gx++) {
			const size_t x = (gx * 2 + 1) * width / (kGridW * 2);
			uint8_t value = 0;
			switch (layout) {
			case LumaLayout::Plane8:
				value = row[x];
				break;
			case LumaLayout::PackedEven:
				value = row[x * 2];
				break;
			case LumaLayout::PackedOdd:
				value = row[x * 2 + 1];
				break;
			case LumaLayout::Plane16Hi:
				value = row[x * 2 + 1]; // kleines Ende: oberes Byte
				break;
			case LumaLayout::Plane16Lo10: {
				unsigned v10 = static_cast<unsigned>(row[x * 2]) |
					       (static_cast<unsigned>(row[x * 2 + 1]) << 8);
				value = static_cast<uint8_t>((v10 >> 2) & 0xFF);
				break;
			}
			case LumaLayout::Pixel4Green:
				value = row[x * 4 + 1];
				break;
			case LumaLayout::Unsupported:
				return false;
			}
			out.v[gy * kGridW + gx] = value;
		}
	}
	return true;
}

double mean_abs_diff(const LumaGrid &a, const LumaGrid &b)
{
	unsigned long sum = 0;
	for (size_t i = 0; i < a.v.size(); i++) {
		int d = static_cast<int>(a.v[i]) - static_cast<int>(b.v[i]);
		sum += static_cast<unsigned long>(d < 0 ? -d : d);
	}
	return static_cast<double>(sum) / static_cast<double>(a.v.size());
}

} // namespace cfm
