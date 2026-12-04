// Liest, ob Fokus, Belichtung und Weißabgleich der Kamera auf Automatik oder manuell stehen (nur lesen).
// Nur für V4L2-Kameras unter Linux; sonst bleibt alles "Unknown".
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

enum class CtrlState { Unknown, Manual, Auto };

struct CameraControls {
	CtrlState focus = CtrlState::Unknown;
	CtrlState exposure = CtrlState::Unknown;
	CtrlState white_balance = CtrlState::Unknown;
	double exposure_ms = 0.0; // Belichtungszeit, nur gültig wenn exposure == Manual, sonst 0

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

// Liest die Schalter im Hintergrund (eine Abfrage dauert bei laufender Kamera 150 bis 220 ms, das darf nie
// im Oberflächen-Thread passieren). Fragt selten ab, weil jede Abfrage USB-Verkehr zur Kamera erzeugt.
class CameraControlsPoller {
public:
	explicit CameraControlsPoller(std::chrono::seconds interval = std::chrono::seconds(15));
	~CameraControlsPoller();
	CameraControlsPoller(const CameraControlsPoller &) = delete;
	CameraControlsPoller &operator=(const CameraControlsPoller &) = delete;

	// Leerer Pfad: nichts abfragen. Ein neuer Pfad löst sofort eine Abfrage aus.
	void set_device(const std::string &device);
	CameraControls latest();

private:
	void run();
	std::chrono::seconds interval_;
	std::mutex m_;
	std::condition_variable cv_;
	std::string device_;
	bool device_changed_ = false;
	bool stop_ = false;
	CameraControls result_;
	std::thread thread_;
};

// device z. B. "/dev/video0". Ein leerer oder unlesbarer Pfad ergibt lauter Unknown.
CameraControls read_camera_controls(const std::string &device);
