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
	// nur /dev/video<Ziffern>, keine Pfadtricks wie /dev/video/../x
	if (device.rfind("/dev/video", 0) != 0 || device.size() <= 10 ||
	    device.find_first_not_of("0123456789", 10) != std::string::npos)
		return r;
	const int fd = open(device.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return r;
	int v = 0;
	if (get_ctrl(fd, V4L2_CID_FOCUS_AUTO, v))
		r.focus = v ? CtrlState::Auto : CtrlState::Manual;
	if (get_ctrl(fd, V4L2_CID_EXPOSURE_AUTO, v))
		r.exposure = (v == V4L2_EXPOSURE_AUTO || v == V4L2_EXPOSURE_APERTURE_PRIORITY) ? CtrlState::Auto
											       : CtrlState::Manual;
	if (r.exposure == CtrlState::Manual && get_ctrl(fd, V4L2_CID_EXPOSURE_ABSOLUTE, v) && v > 0)
		r.exposure_ms = v / 10.0; // Einheit laut V4L2: 100 µs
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

CameraControlsPoller::CameraControlsPoller(std::chrono::seconds interval) : interval_(interval)
{
	thread_ = std::thread([this]() { run(); });
}

CameraControlsPoller::~CameraControlsPoller()
{
	{
		std::lock_guard<std::mutex> g(m_);
		stop_ = true;
	}
	cv_.notify_all();
	if (thread_.joinable())
		thread_.join();
}

void CameraControlsPoller::set_device(const std::string &device)
{
	std::lock_guard<std::mutex> g(m_);
	if (device == device_)
		return;
	device_ = device;
	device_changed_ = true;
	if (device.empty())
		result_ = CameraControls();
	cv_.notify_all();
}

CameraControls CameraControlsPoller::latest()
{
	std::lock_guard<std::mutex> g(m_);
	return result_;
}

void CameraControlsPoller::run()
{
	std::unique_lock<std::mutex> lk(m_);
	while (!stop_) {
		if (device_.empty()) {
			cv_.wait(lk, [this]() { return stop_ || !device_.empty(); });
			continue;
		}
		const std::string dev = device_;
		device_changed_ = false;
		lk.unlock();
		const CameraControls c = read_camera_controls(dev);
		lk.lock();
		if (dev == device_)
			result_ = c;
		cv_.wait_for(lk, interval_, [this]() { return stop_ || device_changed_; });
	}
}
