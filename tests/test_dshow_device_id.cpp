// SPDX-License-Identifier: GPL-2.0-or-later
#include "dshow_device_id.hpp"
#include "doctest.h"

TEST_CASE("DirectShow-ID: Name und Pfad werden am ersten Doppelpunkt getrennt")
{
	DShowDeviceId id;
	REQUIRE(decode_dshow_device_id("Logitech BRIO:usb#22vid_046d#22", id));
	CHECK(id.name == "Logitech BRIO");
	CHECK(id.path == "usb#vid_046d#");
}

TEST_CASE("DirectShow-ID: kodierte Doppelpunkte und Rauten werden zurückgeholt")
{
	// Name "Cam: HD #1" und Pfad "a:b#c" so, wie OBS sie ablegt
	DShowDeviceId id;
	REQUIRE(decode_dshow_device_id("Cam#3A HD #221:a#3Ab#22c", id));
	CHECK(id.name == "Cam: HD #1");
	CHECK(id.path == "a:b#c");
}

TEST_CASE("DirectShow-ID: eine echte Raute vor 3A wird nicht als Doppelpunkt gelesen")
{
	// Der Pfad enthält die Zeichen "#3A" wörtlich: kodiert wird daraus "#223A"
	DShowDeviceId id;
	REQUIRE(decode_dshow_device_id("x:#223A", id));
	CHECK(id.path == "#3A");
}

TEST_CASE("DirectShow-ID: realistischer Pfad")
{
	DShowDeviceId id;
	REQUIRE(decode_dshow_device_id("HD Pro Webcam C920:"
				       "\\\\?\\usb#22vid_046d&pid_082d&mi_00#226&1a2b3c4d&0&0000#22"
				       "{65e8773d-8f56-11d0-bd3b-00a0c911ce86}\\global",
				       id));
	CHECK(id.name == "HD Pro Webcam C920");
	CHECK(id.path == "\\\\?\\usb#vid_046d&pid_082d&mi_00#6&1a2b3c4d&0&0000#"
			 "{65e8773d-8f56-11d0-bd3b-00a0c911ce86}\\global");
}

TEST_CASE("DirectShow-ID: Gerät ohne Pfad ergibt leeren Pfad")
{
	DShowDeviceId id;
	REQUIRE(decode_dshow_device_id("Virtual Cam:", id));
	CHECK(id.name == "Virtual Cam");
	CHECK(id.path.empty());
}

TEST_CASE("DirectShow-ID: ungültige Eingaben")
{
	DShowDeviceId id;
	CHECK_FALSE(decode_dshow_device_id("", id));
	CHECK_FALSE(decode_dshow_device_id("kein Trennzeichen", id));
	// Eine V4L2-Kennung ist keine DirectShow-ID
	CHECK_FALSE(decode_dshow_device_id("/dev/video0", id));
}
