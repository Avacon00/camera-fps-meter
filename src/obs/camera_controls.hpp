// Liest, ob Fokus, Belichtung und Weißabgleich der Kamera auf Automatik oder manuell stehen (nur lesen).
// Nur für V4L2-Kameras unter Linux; sonst bleibt alles "Unknown".
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <string>

enum class CtrlState { Unknown, Manual, Auto };

struct CameraControls {
	CtrlState focus = CtrlState::Unknown;
	CtrlState exposure = CtrlState::Unknown;
	CtrlState white_balance = CtrlState::Unknown;

	bool any_known() const
	{
		return focus != CtrlState::Unknown || exposure != CtrlState::Unknown ||
		       white_balance != CtrlState::Unknown;
	}
	bool any_auto() const
	{
		return focus == CtrlState::Auto || exposure == CtrlState::Auto || white_balance == CtrlState::Auto;
	}
};

// device z. B. "/dev/video0". Ein leerer oder unlesbarer Pfad ergibt lauter Unknown.
CameraControls read_camera_controls(const std::string &device);
