// SPDX-License-Identifier: GPL-2.0-or-later
#include "csv_format.hpp"

#include <charconv>

namespace cfm {

namespace {
std::string num(double v, int decimals)
{
	char buf[48];
	auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed, decimals);
	return std::string(buf, r.ptr);
}

std::string clean_field(const std::string &s)
{
	std::string out;
	for (char c : s)
		out += (c == ';' || c == '\n' || c == '\r') ? ' ' : c;
	return out;
}
} // namespace

std::string frame_csv_header()
{
	return "frame;time_s;interval_ms;difference;format;width;height\n";
}

std::string frame_csv_row(uint64_t index, double time_s, double interval_ms, double diff, const std::string &format,
			  uint32_t width, uint32_t height)
{
	std::string r = std::to_string(index) + ";" + num(time_s, 6) + ";";
	if (interval_ms >= 0.0)
		r += num(interval_ms, 3);
	r += ";";
	if (diff >= 0.0)
		r += num(diff, 5);
	r += ";" + clean_field(format) + ";" + std::to_string(width) + ";" + std::to_string(height) + "\n";
	return r;
}

std::string second_csv_header()
{
	return "second;delivered;new;new_from;new_to;status;largest_gap_ms;format;warming_up\n";
}

std::string second_csv_row(int second, const Snapshot &s, const std::string &format)
{
	return std::to_string(second) + ";" + num(s.delivered_fps, 1) + ";" + num(s.new_fps, 1) + ";" +
	       num(s.new_fps_low, 1) + ";" + num(s.new_fps_high, 1) + ";" + status_id(s.status) + ";" +
	       num(s.max_gap_ms, 1) + ";" + clean_field(format) + ";" + (s.warming_up ? "1" : "0") + "\n";
}

const char *status_id(NewStatus s)
{
	switch (s) {
	case NewStatus::Learning:
		return "learning";
	case NewStatus::NoRepeats:
		return "no_repeats";
	case NewStatus::Separated:
		return "separated";
	case NewStatus::Unsure:
		return "unsure";
	case NewStatus::Quiet:
		return "quiet";
	}
	return "?";
}

std::string safe_file_part(const std::string &name)
{
	std::string out;
	for (unsigned char c : name) {
		const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
				c == '-' || c == '_';
		out += ok ? static_cast<char>(c) : '_';
	}
	return out.empty() ? "camera" : out;
}

} // namespace cfm
