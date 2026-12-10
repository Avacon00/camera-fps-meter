// Zerlegt die Geräte-ID der DirectShow-Quelle von OBS ("Video Capture Device", Eigenschaft video_device_id).
// OBS speichert sie als "<Name>:<Pfad>"; in beiden Teilen sind '#' als "#22" und ':' als "#3A" kodiert
// (OBS: plugins/win-dshow/encode-dstr.hpp). Name ist der FriendlyName, Pfad der DevicePath des Geräts.
// Ohne OBS- und Windows-Abhängigkeit, damit es auf jeder Plattform getestet werden kann.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <string>

struct DShowDeviceId {
	std::string name; // UTF-8
	std::string path; // UTF-8; leer bei Geräten ohne Pfad
};

namespace dshow_id_detail {
inline void replace_all(std::string &s, const std::string &from, const std::string &to)
{
	std::size_t pos = 0;
	while ((pos = s.find(from, pos)) != std::string::npos) {
		s.replace(pos, from.size(), to);
		pos += to.size();
	}
}

// Gleiche Reihenfolge wie decode_dstr in OBS: erst ':' zurückholen, dann '#'.
inline void decode(std::string &s)
{
	replace_all(s, "#3A", ":");
	replace_all(s, "#22", "#");
}
} // namespace dshow_id_detail

// false bei leerer ID oder ohne Trennzeichen; sonst sind name und path dekodiert.
inline bool decode_dshow_device_id(const std::string &id, DShowDeviceId &out)
{
	const std::size_t colon = id.find(':');
	if (id.empty() || colon == std::string::npos)
		return false;
	out.name = id.substr(0, colon);
	out.path = id.substr(colon + 1);
	dshow_id_detail::decode(out.name);
	dshow_id_detail::decode(out.path);
	return true;
}
