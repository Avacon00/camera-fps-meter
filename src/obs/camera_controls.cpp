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
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dshow.h>
#include <ocidl.h>

#include <string>

#include "dshow_device_id.hpp"

namespace {
// Gibt eine COM-Schnittstelle beim Verlassen des Bereichs frei.
template<class T> class ComPtr {
public:
	ComPtr() = default;
	~ComPtr() { reset(); }
	ComPtr(const ComPtr &) = delete;
	ComPtr &operator=(const ComPtr &) = delete;
	T *get() const { return p_; }
	T *operator->() const { return p_; }
	// Für Ausgabeparameter; gibt einen vorherigen Inhalt frei.
	T **put()
	{
		reset();
		return &p_;
	}
	void reset()
	{
		if (p_) {
			p_->Release();
			p_ = nullptr;
		}
	}

private:
	T *p_ = nullptr;
};

// COM für den aufrufenden Thread (der Poller-Thread hat es sonst nicht).
class ComInit {
public:
	ComInit() : hr_(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
	~ComInit()
	{
		if (SUCCEEDED(hr_))
			CoUninitialize();
	}
	ComInit(const ComInit &) = delete;
	ComInit &operator=(const ComInit &) = delete;
	// RPC_E_CHANGED_MODE: Der Thread hat COM schon anders gestartet, benutzbar bleibt es trotzdem.
	bool ok() const { return SUCCEEDED(hr_) || hr_ == RPC_E_CHANGED_MODE; }

private:
	HRESULT hr_;
};

std::wstring to_wide(const std::string &s)
{
	if (s.empty())
		return std::wstring();
	const int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
	if (len <= 0)
		return std::wstring();
	std::wstring w(static_cast<size_t>(len), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], len);
	return w;
}

bool equal_ignore_case(const std::wstring &a, const std::wstring &b)
{
	return CompareStringOrdinal(a.c_str(), static_cast<int>(a.size()), b.c_str(), static_cast<int>(b.size()),
				    TRUE) == CSTR_EQUAL;
}

std::wstring read_property(IPropertyBag *bag, const wchar_t *key)
{
	VARIANT v;
	VariantInit(&v);
	std::wstring out;
	if (SUCCEEDED(bag->Read(key, &v, nullptr)) && v.vt == VT_BSTR && v.bstrVal)
		out = v.bstrVal;
	VariantClear(&v);
	return out;
}

// Sucht die Kamera in der DirectShow-Geräteliste (wie OBS: FriendlyName und DevicePath) und öffnet ihren Filter.
// Mit Pfad zählt nur der Pfad (zwei gleiche Kameras haben denselben Namen), ohne Pfad der Name.
bool open_camera_filter(const DShowDeviceId &want, ComPtr<IBaseFilter> &filter)
{
	ComPtr<ICreateDevEnum> dev_enum;
	if (FAILED(CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
				    IID_PPV_ARGS(dev_enum.put()))))
		return false;
	ComPtr<IEnumMoniker> monikers;
	// S_FALSE heißt: keine Geräte in dieser Kategorie
	if (dev_enum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, monikers.put(), 0) != S_OK)
		return false;

	const std::wstring want_name = to_wide(want.name);
	const std::wstring want_path = to_wide(want.path);
	for (;;) {
		ComPtr<IMoniker> moniker;
		ULONG fetched = 0;
		if (monikers->Next(1, moniker.put(), &fetched) != S_OK)
			return false;
		ComPtr<IPropertyBag> bag;
		if (FAILED(moniker->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(bag.put()))))
			continue;
		const bool match = want_path.empty()
					   ? equal_ignore_case(read_property(bag.get(), L"FriendlyName"), want_name)
					   : equal_ignore_case(read_property(bag.get(), L"DevicePath"), want_path);
		if (match && SUCCEEDED(moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(filter.put()))))
			return true;
	}
}

CtrlState state_from_flags(long flags, long auto_flag)
{
	return (flags & auto_flag) ? CtrlState::Auto : CtrlState::Manual;
}
} // namespace

// device ist die video_device_id der DirectShow-Quelle in OBS. Ein Gerät ohne die jeweilige Steuerung
// (Capture-Karten, viele virtuelle Kameras) ergibt Unknown. Die Belichtungszeit in ms bleibt 0: DirectShow
// liefert sie nur als log2(Sekunden), also in Zweierstufen, zu grob für eine Aussage über das Soll.
CameraControls read_camera_controls(const std::string &device)
{
	CameraControls r;
	DShowDeviceId want;
	if (!decode_dshow_device_id(device, want) || (want.name.empty() && want.path.empty()))
		return r;
	const ComInit com;
	if (!com.ok())
		return r;
	ComPtr<IBaseFilter> filter;
	if (!open_camera_filter(want, filter))
		return r;

	long value = 0;
	long flags = 0;
	ComPtr<IAMCameraControl> camera;
	if (SUCCEEDED(filter->QueryInterface(IID_PPV_ARGS(camera.put())))) {
		if (SUCCEEDED(camera->Get(CameraControl_Focus, &value, &flags)))
			r.focus = state_from_flags(flags, CameraControl_Flags_Auto);
		if (SUCCEEDED(camera->Get(CameraControl_Exposure, &value, &flags)))
			r.exposure = state_from_flags(flags, CameraControl_Flags_Auto);
	}
	ComPtr<IAMVideoProcAmp> proc_amp;
	if (SUCCEEDED(filter->QueryInterface(IID_PPV_ARGS(proc_amp.put())))) {
		if (SUCCEEDED(proc_amp->Get(VideoProcAmp_WhiteBalance, &value, &flags)))
			r.white_balance = state_from_flags(flags, VideoProcAmp_Flags_Auto);
	}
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
