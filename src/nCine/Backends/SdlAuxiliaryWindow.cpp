#include "SdlAuxiliaryWindow.h"

#if defined(NCINE_HAS_AUXILIARY_WINDOWS)

#include "AuxiliaryWindowWin32.h"
#include "../Graphics/AuxiliaryWindowPresenter.h"

#include <algorithm>
#include <cstring>

namespace nCine::Backends
{
	namespace
	{
		// Auxiliary windows that exist, while there's any, a click that activates a window isn't swallowed by SDL, the
		// pointer goes back and forth between them and the main window, which would lose every first click
		std::int32_t WindowCount = 0;

		void UpdateFocusClickThrough()
		{
			SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, WindowCount > 0 ? "1" : "0");
		}

#if defined(DEATH_TARGET_WINDOWS)
		void* GetNativeWindow(SDL_Window* window)
		{
			return SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
		}
#endif
	}

	bool SdlAuxiliaryWindow::IsSupported()
	{
		if (!AuxiliaryWindowPresenter::IsSupported()) {
			return false;
		}
		// Wayland doesn't let an application put its windows where it wants
		const char* driver = SDL_GetCurrentVideoDriver();
		return (driver == nullptr || std::strcmp(driver, "wayland") != 0);
	}

	std::unique_ptr<SdlAuxiliaryWindow> SdlAuxiliaryWindow::Create(const AuxiliaryWindowDesc& desc)
	{
		if (!IsSupported()) {
			return nullptr;
		}
		std::unique_ptr<SdlAuxiliaryWindow> window(new SdlAuxiliaryWindow(desc));
		if (window->_window == nullptr || window->_presenter == nullptr) {
			return nullptr;
		}
		return window;
	}

	SdlAuxiliaryWindow::SdlAuxiliaryWindow(const AuxiliaryWindowDesc& desc)
		: _popup(desc.Popup)
	{
		SDL_WindowFlags flags = SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#if !defined(DEATH_TARGET_WINDOWS)
		// On Windows the window is given its place by SetupAuxiliaryWindowWin32(), elsewhere a popup stays off the taskbar this way
		if (desc.Popup) {
			flags |= SDL_WINDOW_UTILITY;
		}
#endif
#if defined(WITH_RHI_GL)
		flags |= SDL_WINDOW_OPENGL;
#elif defined(WITH_RHI_VULKAN)
		flags |= SDL_WINDOW_VULKAN;
#elif defined(WITH_RHI_METAL)
		flags |= SDL_WINDOW_METAL;
#endif
		std::int32_t width = std::max(desc.Bounds.W, 1), height = std::max(desc.Bounds.H, 1);
		_window = SDL_CreateWindow("", width, height, flags);
		if (_window != nullptr) {
			SDL_SetWindowPosition(_window, desc.Bounds.X, desc.Bounds.Y);
		}
		if (_window == nullptr) {
			LOGE("A window besides the main one couldn't be created: {}", SDL_GetError());
			return;
		}
		SDL_StartTextInput(_window);
		_id = SDL_GetWindowID(_window);
		_size = Vector2i(width, height);
		WindowCount++;
		UpdateFocusClickThrough();

#if defined(DEATH_TARGET_WINDOWS)
		_roundedCorners = SetupAuxiliaryWindowWin32(GetNativeWindow(_window), GetNativeWindow(SdlGfxDevice::GetWindowHandle()), desc.Popup, desc.PassThrough);
#else
		// In front of the main window
		SDL_SetWindowParent(_window, SdlGfxDevice::GetWindowHandle());
#endif

		RHI::AuxiliarySwapchainDesc native;
#if defined(WITH_RHI_GL)
		// A context of its own sharing the objects of the main one, so the swap interval of the main window stays
		SDL_Window* mainWindow = SdlGfxDevice::GetWindowHandle();
		SDL_GLContext mainContext = SdlGfxDevice::GetGlContextHandle();
		SDL_GL_MakeCurrent(mainWindow, mainContext);
		SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
		_glContext = SDL_GL_CreateContext(_window);
		SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
		if (_glContext == nullptr) {
			LOGE("A context of a window besides the main one couldn't be created: {}", SDL_GetError());
			SDL_GL_MakeCurrent(mainWindow, mainContext);
			return;
		}
		SDL_GL_SetSwapInterval(0);
		SDL_GL_MakeCurrent(mainWindow, mainContext);
		SDL_Window* window = _window;
		SDL_GLContext context = _glContext;
		native.MakeCurrent = [window, context]() {
			return SDL_GL_MakeCurrent(window, context);
		};
		native.SwapBuffers = [window]() {
			SDL_GL_SwapWindow(window);
		};
		native.RestoreMain = []() {
			SDL_GL_MakeCurrent(SdlGfxDevice::GetWindowHandle(), SdlGfxDevice::GetGlContextHandle());
		};
#elif defined(WITH_RHI_D3D11)
		native.WindowHandle = GetNativeWindow(_window);
#else
		// Vulkan and Metal make the surface or the layer of the SDL window itself
		native.WindowHandle = _window;
#endif
		_presenter = AuxiliaryWindowPresenter::Create(Death::move(native), GetPixelSize());
	}

	SdlAuxiliaryWindow::~SdlAuxiliaryWindow()
	{
		// The presenter goes first, it may still use the context or the window
		_presenter = nullptr;
#if defined(WITH_RHI_GL)
		if (_glContext != nullptr) {
			SDL_GL_DestroyContext(_glContext);
			SDL_GL_MakeCurrent(SdlGfxDevice::GetWindowHandle(), SdlGfxDevice::GetGlContextHandle());
		}
#endif
		if (_window != nullptr) {
			SDL_DestroyWindow(_window);
			WindowCount--;
			UpdateFocusClickThrough();
		}
	}

	void SdlAuxiliaryWindow::SetBounds(const Recti& bounds)
	{
		std::int32_t width = std::max(bounds.W, 1), height = std::max(bounds.H, 1);
		Vector2i position;
		SDL_GetWindowPosition(_window, &position.X, &position.Y);
		if (position.X != bounds.X || position.Y != bounds.Y) {
			SDL_SetWindowPosition(_window, bounds.X, bounds.Y);
		}
		if (width != _size.X || height != _size.Y) {
			SDL_SetWindowSize(_window, width, height);
			_size = Vector2i(width, height);
		}
	}

	Recti SdlAuxiliaryWindow::GetBounds() const
	{
		Recti bounds;
		SDL_GetWindowPosition(_window, &bounds.X, &bounds.Y);
		SDL_GetWindowSize(_window, &bounds.W, &bounds.H);
		return bounds;
	}

	Vector2i SdlAuxiliaryWindow::GetPixelSize() const
	{
		Vector2i size;
		SdlGfxDevice::QueryDrawableSize(_window, _size.X, _size.Y, size.X, size.Y);
		return size;
	}

	float SdlAuxiliaryWindow::GetContentScale() const
	{
		// The units of windows are pixels on some systems, the scale of the display is told apart
		float scale = SDL_GetWindowDisplayScale(_window);
		return (scale > 0.0f ? scale : 1.0f);
	}

	bool SdlAuxiliaryWindow::IsFocused() const
	{
		return (SDL_GetKeyboardFocus() == _window);
	}

	void SdlAuxiliaryWindow::Raise()
	{
		SDL_RaiseWindow(_window);
	}

	void SdlAuxiliaryWindow::SetTitle(StringView title)
	{
		SDL_SetWindowTitle(_window, String::nullTerminatedView(title).data());
	}

	void SdlAuxiliaryWindow::SetVisible(bool visible, bool activate)
	{
		if (!visible) {
			SDL_HideWindow(_window);
			return;
		}
		// A popup never takes the focus from the window it was shown from
		activate = (activate && !_popup);
		SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, activate ? "1" : "0");
		SDL_ShowWindow(_window);
		if (activate) {
			SDL_RaiseWindow(_window);
		}
	}
}

#endif
