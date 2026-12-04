// SPDX-License-Identifier: GPL-2.0-or-later
#include "separation.hpp"

#include <algorithm>
#include <cmath>

namespace cfm {

double quantile_sorted(const std::vector<double> &sorted, double q)
{
	if (sorted.empty())
		return 0.0;
	size_t i = static_cast<size_t>(q * static_cast<double>(sorted.size()));
	return sorted[std::min(sorted.size() - 1, i)];
}

Separation find_separation(const std::vector<double> &diffs, double noise_limit)
{
	std::vector<double> pos;
	pos.reserve(diffs.size());
	for (double d : diffs)
		if (d > 0.0)
			pos.push_back(d);
	if (pos.size() < 20)
		return {};
	std::sort(pos.begin(), pos.end());

	// Zwei-Gruppen-Schnitt im Logarithmus (Otsu): größte Streuung zwischen den Gruppen.
	const size_t n = pos.size();
	std::vector<double> logs(n);
	double total = 0.0;
	for (size_t i = 0; i < n; i++) {
		logs[i] = std::log10(pos[i] + 0.001);
		total += logs[i];
	}
	double left = 0.0, best = -1.0;
	size_t cut = 0;
	for (size_t i = 1; i < n; i++) {
		left += logs[i - 1];
		double gap = left / static_cast<double>(i) - (total - left) / static_cast<double>(n - i);
		double score = static_cast<double>(i) * static_cast<double>(n - i) * gap * gap;
		if (score > best) {
			best = score;
			cut = i;
		}
	}
	if (cut == 0)
		return {};

	std::vector<double> lower(pos.begin(), pos.begin() + static_cast<long>(cut));
	std::vector<double> upper(pos.begin() + static_cast<long>(cut), pos.end());
	if (static_cast<double>(std::min(lower.size(), upper.size())) < 0.03 * static_cast<double>(n))
		return {};
	double lower_high = quantile_sorted(lower, 0.95);
	double upper_low = quantile_sorted(upper, 0.05);
	if (upper_low <= 2.0 * lower_high)
		return {};

	Separation s;
	s.found = true;
	s.threshold = std::sqrt(lower_high * upper_low);
	s.confident = lower_high < noise_limit && upper_low > 3.0 * lower_high;
	return s;
}

} // namespace cfm
