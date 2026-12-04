// SPDX-License-Identifier: GPL-2.0-or-later
#include "camera_controls.hpp"

#ifdef __linux__
#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {
bool get_ctrl(int fd, unsigned id, int &value)
{
	struct v4l2_control c = {};
	c.id = id;
	if (ioctl(fd, VIDIOC_G_CTRL, &c) != 0)
		return false;
	value = c.value;
	return true;
}
} // namespace

CameraControls read_camera_controls(const std::string &device)
{
	CameraControls r;
	if (device.rfind("/dev/video", 0) != 0)
		return r;
	const int fd = open(device.c_str(), O_RDWR | O_NONBLOCK);
	if (fd < 0)
		return r;
	int v = 0;
	if (get_ctrl(fd, V4L2_CID_FOCUS_AUTO, v))
		r.focus = v ? CtrlState::Auto : CtrlState::Manual;
	if (get_ctrl(fd, V4L2_CID_EXPOSURE_AUTO, v))
		r.exposure = (v == V4L2_EXPOSURE_AUTO || v == V4L2_EXPOSURE_APERTURE_PRIORITY) ? CtrlState::Auto
												 : CtrlState::Manual;
	if (get_ctrl(fd, V4L2_CID_AUTO_WHITE_BALANCE, v))
		r.white_balance = v ? CtrlState::Auto : CtrlState::Manual;
	close(fd);
	return r;
}
#else
CameraControls read_camera_controls(const std::string &)
{
	return {};
}
#endif
