// SPDX-License-Identifier: GPL-2.0-or-later
#include <vector>

#include "doctest.h"
#include "separation.hpp"
#include "test_helpers.hpp"

using namespace cfm;

namespace {
std::vector<double> two_groups(double lo_a, double lo_b, double hi_a, double hi_b, int n_lo, int n_hi)
{
	Lcg r;
	std::vector<double> v;
	for (int i = 0; i < n_lo; i++)
		v.push_back(r.between(lo_a, lo_b));
	for (int i = 0; i < n_hi; i++)
		v.push_back(r.between(hi_a, hi_b));
	return v;
}
} // namespace

TEST_CASE("zu wenige Werte: keine Aussage")
{
	CHECK_FALSE(find_separation(two_groups(0.1, 0.2, 3, 6, 5, 5)).found);
}

TEST_CASE("klar getrennte Gruppen werden sicher erkannt")
{
	Separation s = find_separation(two_groups(0.1, 0.3, 3, 6, 100, 100));
	CHECK(s.found);
	CHECK(s.confident);
	CHECK(s.threshold > 0.3);
	CHECK(s.threshold < 3.0);
}

TEST_CASE("eine einzige Gruppe: keine Trennung")
{
	CHECK_FALSE(find_separation(two_groups(2.0, 4.0, 2.0, 4.0, 100, 100)).found);
}

TEST_CASE("Gruppen zu nah beieinander: keine Trennung")
{
	CHECK_FALSE(find_separation(two_groups(1.0, 1.2, 1.5, 1.9, 100, 100)).found);
}

TEST_CASE("getrennt, aber die untere Gruppe liegt über dem Rauschen: nicht sicher")
{
	Separation s = find_separation(two_groups(0.7, 0.9, 6, 8, 100, 100));
	CHECK(s.found);
	CHECK_FALSE(s.confident);
}

TEST_CASE("sehr kleine Gruppe (unter 3 Prozent) zählt nicht")
{
	CHECK_FALSE(find_separation(two_groups(0.1, 0.3, 3, 6, 2, 200)).found);
}

TEST_CASE("Nullen werden ignoriert")
{
	std::vector<double> v = two_groups(0.1, 0.3, 3, 6, 100, 100);
	v.insert(v.end(), 500, 0.0);
	CHECK(find_separation(v).found);
}
