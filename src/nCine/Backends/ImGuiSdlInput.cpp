// Based on "imgui/backends/imgui_impl_sdl.cpp".
#if defined(WITH_IMGUI)

#include "ImGuiSdlInput.h"
#include "SdlGfxDevice.h"
#include "../Input/ImGuiJoyMappedInput.h"

#if !(defined(DEATH_TARGET_EMSCRIPTEN))
#define SDL_HAS_CAPTURE_AND_GLOBAL_MOUSE 1
#else
#define SDL_HAS_CAPTURE_AND_GLOBAL_MOUSE 0
#endif

#if defined(IMGUI_HAS_VIEWPORT) && defined(DEATH_TARGET_WINDOWS)
extern "C" IMAGE_DOS_HEADER __ImageBase;
#endif

namespace nCine::Backends
{
	namespace
	{
		struct ViewportData
		{
			SDL_Window* Window;
			Uint32 WindowID; // Stored in ImGuiViewport::PlatformHandle. Use SDL_GetWindowFromID() to get SDL_Window* from Uint32 WindowID.
			bool WindowOwned;
			SDL_GLContext GLContext;

			ViewportData()
				: Window(nullptr), WindowID(0), WindowOwned(false), GLContext(nullptr)
			{
			}

			~ViewportData()
			{
				IM_ASSERT(Window == nullptr && GLContext == nullptr);
			}
		};

#if defined(IMGUI_HAS_VIEWPORT)
#if defined(DEATH_TARGET_WINDOWS)
		HICON windowIcon = NULL;
		HICON windowIconSmall = NULL;
#endif

		static ImGuiViewport* getViewportForWindowID(Uint32 windowId)
		{
			return ImGui::FindViewportByPlatformHandle((void*)(intptr_t)windowId);
		}
#endif

		void SetClipboardText(ImGuiContext* ctx, const char* text)
		{
			SDL_SetClipboardText(text);
		}

		void setPlatformImeData(ImGuiContext* ctx, ImGuiViewport* viewport, ImGuiPlatformImeData* data)
		{
			if (data->WantVisible) {
				SDL_Rect r;
				r.x = static_cast<int>(data->InputPos.x);
				r.y = static_cast<int>(data->InputPos.y);
				r.w = 1;
				r.h = static_cast<int>(data->InputLineHeight);
				// SDL3: SDL_SetTextInputRect -> SDL_SetTextInputArea (per-window, plus a cursor offset)
				SDL_Window* imeWindow = SDL_GetKeyboardFocus();
				if (imeWindow != nullptr) {
					SDL_SetTextInputArea(imeWindow, &r, 0);
				}
			}
		}

		ImGuiKey sdlKeycodeToImGuiKey(int keycode)
		{
			switch (keycode) {
				case SDLK_TAB:
					return ImGuiKey_Tab;
				case SDLK_LEFT:
					return ImGuiKey_LeftArrow;
				case SDLK_RIGHT:
					return ImGuiKey_RightArrow;
				case SDLK_UP:
					return ImGuiKey_UpArrow;
				case SDLK_DOWN:
					return ImGuiKey_DownArrow;
				case SDLK_PAGEUP:
					return ImGuiKey_PageUp;
				case SDLK_PAGEDOWN:
					return ImGuiKey_PageDown;
				case SDLK_HOME:
					return ImGuiKey_Home;
				case SDLK_END:
					return ImGuiKey_End;
				case SDLK_INSERT:
					return ImGuiKey_Insert;
				case SDLK_DELETE:
					return ImGuiKey_Delete;
				case SDLK_BACKSPACE:
					return ImGuiKey_Backspace;
				case SDLK_SPACE:
					return ImGuiKey_Space;
				case SDLK_RETURN:
					return ImGuiKey_Enter;
				case SDLK_ESCAPE:
					return ImGuiKey_Escape;
				case SDLK_APOSTROPHE:
					return ImGuiKey_Apostrophe;
				case SDLK_COMMA:
					return ImGuiKey_Comma;
				case SDLK_MINUS:
					return ImGuiKey_Minus;
				case SDLK_PERIOD:
					return ImGuiKey_Period;
				case SDLK_SLASH:
					return ImGuiKey_Slash;
				case SDLK_SEMICOLON:
					return ImGuiKey_Semicolon;
				case SDLK_EQUALS:
					return ImGuiKey_Equal;
				case SDLK_LEFTBRACKET:
					return ImGuiKey_LeftBracket;
				case SDLK_BACKSLASH:
					return ImGuiKey_Backslash;
				case SDLK_RIGHTBRACKET:
					return ImGuiKey_RightBracket;
				case SDLK_GRAVE:
					return ImGuiKey_GraveAccent;
				case SDLK_CAPSLOCK:
					return ImGuiKey_CapsLock;
				case SDLK_SCROLLLOCK:
					return ImGuiKey_ScrollLock;
				case SDLK_NUMLOCKCLEAR:
					return ImGuiKey_NumLock;
				case SDLK_PRINTSCREEN:
					return ImGuiKey_PrintScreen;
				case SDLK_PAUSE:
					return ImGuiKey_Pause;
				case SDLK_KP_0:
					return ImGuiKey_Keypad0;
				case SDLK_KP_1:
					return ImGuiKey_Keypad1;
				case SDLK_KP_2:
					return ImGuiKey_Keypad2;
				case SDLK_KP_3:
					return ImGuiKey_Keypad3;
				case SDLK_KP_4:
					return ImGuiKey_Keypad4;
				case SDLK_KP_5:
					return ImGuiKey_Keypad5;
				case SDLK_KP_6:
					return ImGuiKey_Keypad6;
				case SDLK_KP_7:
					return ImGuiKey_Keypad7;
				case SDLK_KP_8:
					return ImGuiKey_Keypad8;
				case SDLK_KP_9:
					return ImGuiKey_Keypad9;
				case SDLK_KP_PERIOD:
					return ImGuiKey_KeypadDecimal;
				case SDLK_KP_DIVIDE:
					return ImGuiKey_KeypadDivide;
				case SDLK_KP_MULTIPLY:
					return ImGuiKey_KeypadMultiply;
				case SDLK_KP_MINUS:
					return ImGuiKey_KeypadSubtract;
				case SDLK_KP_PLUS:
					return ImGuiKey_KeypadAdd;
				case SDLK_KP_ENTER:
					return ImGuiKey_KeypadEnter;
				case SDLK_KP_EQUALS:
					return ImGuiKey_KeypadEqual;
				case SDLK_LCTRL:
					return ImGuiKey_LeftCtrl;
				case SDLK_LSHIFT:
					return ImGuiKey_LeftShift;
				case SDLK_LALT:
					return ImGuiKey_LeftAlt;
				case SDLK_LGUI:
					return ImGuiKey_LeftSuper;
				case SDLK_RCTRL:
					return ImGuiKey_RightCtrl;
				case SDLK_RSHIFT:
					return ImGuiKey_RightShift;
				case SDLK_RALT:
					return ImGuiKey_RightAlt;
				case SDLK_RGUI:
					return ImGuiKey_RightSuper;
				case SDLK_APPLICATION:
					return ImGuiKey_Menu;
				case SDLK_0:
					return ImGuiKey_0;
				case SDLK_1:
					return ImGuiKey_1;
				case SDLK_2:
					return ImGuiKey_2;
				case SDLK_3:
					return ImGuiKey_3;
				case SDLK_4:
					return ImGuiKey_4;
				case SDLK_5:
					return ImGuiKey_5;
				case SDLK_6:
					return ImGuiKey_6;
				case SDLK_7:
					return ImGuiKey_7;
				case SDLK_8:
					return ImGuiKey_8;
				case SDLK_9:
					return ImGuiKey_9;
				case SDLK_A:
					return ImGuiKey_A;
				case SDLK_B:
					return ImGuiKey_B;
				case SDLK_C:
					return ImGuiKey_C;
				case SDLK_D:
					return ImGuiKey_D;
				case SDLK_E:
					return ImGuiKey_E;
				case SDLK_F:
					return ImGuiKey_F;
				case SDLK_G:
					return ImGuiKey_G;
				case SDLK_H:
					return ImGuiKey_H;
				case SDLK_I:
					return ImGuiKey_I;
				case SDLK_J:
					return ImGuiKey_J;
				case SDLK_K:
					return ImGuiKey_K;
				case SDLK_L:
					return ImGuiKey_L;
				case SDLK_M:
					return ImGuiKey_M;
				case SDLK_N:
					return ImGuiKey_N;
				case SDLK_O:
					return ImGuiKey_O;
				case SDLK_P:
					return ImGuiKey_P;
				case SDLK_Q:
					return ImGuiKey_Q;
				case SDLK_R:
					return ImGuiKey_R;
				case SDLK_S:
					return ImGuiKey_S;
				case SDLK_T:
					return ImGuiKey_T;
				case SDLK_U:
					return ImGuiKey_U;
				case SDLK_V:
					return ImGuiKey_V;
				case SDLK_W:
					return ImGuiKey_W;
				case SDLK_X:
					return ImGuiKey_X;
				case SDLK_Y:
					return ImGuiKey_Y;
				case SDLK_Z:
					return ImGuiKey_Z;
				case SDLK_F1:
					return ImGuiKey_F1;
				case SDLK_F2:
					return ImGuiKey_F2;
				case SDLK_F3:
					return ImGuiKey_F3;
				case SDLK_F4:
					return ImGuiKey_F4;
				case SDLK_F5:
					return ImGuiKey_F5;
				case SDLK_F6:
					return ImGuiKey_F6;
				case SDLK_F7:
					return ImGuiKey_F7;
				case SDLK_F8:
					return ImGuiKey_F8;
				case SDLK_F9:
					return ImGuiKey_F9;
				case SDLK_F10:
					return ImGuiKey_F10;
				case SDLK_F11:
					return ImGuiKey_F11;
				case SDLK_F12:
					return ImGuiKey_F12;
			}
			return ImGuiKey_None;
		}

		void updateKeyModifiers(SDL_Keymod sdlKeyMods)
		{
			ImGuiIO& io = ImGui::GetIO();
			io.AddKeyEvent(ImGuiMod_Ctrl, (sdlKeyMods & SDL_KMOD_CTRL) != 0);
			io.AddKeyEvent(ImGuiMod_Shift, (sdlKeyMods & SDL_KMOD_SHIFT) != 0);
			io.AddKeyEvent(ImGuiMod_Alt, (sdlKeyMods & SDL_KMOD_ALT) != 0);
			io.AddKeyEvent(ImGuiMod_Super, (sdlKeyMods & SDL_KMOD_GUI) != 0);
		}

		void updateGamepadButton(ImVector<SDL_Gamepad*>& gamepads, ImGuiIO& io, ImGuiKey key, SDL_GamepadButton buttonNo)
		{
			bool mergedValue = false;
			for (SDL_Gamepad* gamepad : gamepads)
				mergedValue |= SDL_GetGamepadButton(gamepad, buttonNo) != 0;
			io.AddKeyEvent(key, mergedValue);
		}

		float saturate(float v)
		{
			return (v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v));
		}

		void updateGamepadAnalog(ImVector<SDL_Gamepad*>& gamepads, ImGuiIO& io, ImGuiKey key, SDL_GamepadAxis axisNo, float v0, float v1)
		{
			float mergedValue = 0.0f;
			for (SDL_Gamepad* gamepad : gamepads) {
				const float vn = saturate(static_cast<float>(SDL_GetGamepadAxis(gamepad, axisNo) - v0) / static_cast<float>(v1 - v0));
				if (mergedValue < vn) {
					mergedValue = vn;
				}
			}
			io.AddKeyAnalogEvent(key, mergedValue > 0.1f, mergedValue);
		}
	}

	bool ImGuiSdlInput::_inputEnabled = true;
	SDL_Window* ImGuiSdlInput::_window = nullptr;
	unsigned long int ImGuiSdlInput::_time = 0;
	char* ImGuiSdlInput::_clipboardTextData = nullptr;
	bool ImGuiSdlInput::_wantUpdateMonitors = false;
	unsigned int ImGuiSdlInput::_mouseWindowID = 0;
	int ImGuiSdlInput::_mouseButtonsDown = 0;
	SDL_Cursor* ImGuiSdlInput::_mouseCursors[ImGuiMouseCursor_COUNT] = {};
	SDL_Cursor* ImGuiSdlInput::_mouseLastCursor = nullptr;
	unsigned int ImGuiSdlInput::_mouseLastLeaveFrame = 0;
	bool ImGuiSdlInput::_mouseCanUseGlobalState = false;

	ImVector<SDL_Gamepad*> ImGuiSdlInput::_gamepads;
	ImGuiSdlInput::GamepadMode ImGuiSdlInput::_gamepadMode = ImGuiSdlInput::GamepadMode::AutoFirst;
	bool ImGuiSdlInput::_wantUpdateGamepadsList = false;

	void ImGuiSdlInput::Init(SDL_Window* window, SDL_GLContext glContextHandle)
	{
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();

		ImGuiIO& io = ImGui::GetIO();
		ImGuiPlatformIO& pio = ImGui::GetPlatformIO();

		// Check and store if we are on a SDL backend that supports global mouse position
		// ("wayland" and "rpi" don't support it, but we chose to use a white-list instead of a black-list)
		_mouseCanUseGlobalState = false;
#if SDL_HAS_CAPTURE_AND_GLOBAL_MOUSE
		const char* sdlBackend = SDL_GetCurrentVideoDriver();
		static const char* globalMouseWhitelist[] = { "windows", "cocoa", "x11", "DIVE", "VMAN" };
		for (int n = 0; n < IM_ARRAYSIZE(globalMouseWhitelist); n++) {
			if (strncmp(sdlBackend, globalMouseWhitelist[n], strlen(globalMouseWhitelist[n])) == 0) {
				_mouseCanUseGlobalState = true;
				break;
			}
		}
#endif

		// Setup backend capabilities flags
		io.BackendPlatformName = "nCine_SDL3";
		io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors; // We can honor GetMouseCursor() values (optional)
		io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos; // We can honor io.WantSetMousePos requests (optional, rarely used)

		_window = window;

		pio.Platform_SetClipboardTextFn = SetClipboardText;
		pio.Platform_GetClipboardTextFn = GetClipboardText;
		pio.Platform_ClipboardUserData = nullptr;
		pio.Platform_SetImeDataFn = setPlatformImeData;

#if defined(IMGUI_HAS_DOCK)
		// Update monitor a first time during init
		UpdateMonitors();
#endif

		// Gamepad handling
		_gamepadMode = GamepadMode::AutoFirst;
		_wantUpdateGamepadsList = true;

		// Load mouse cursors
		_mouseCursors[ImGuiMouseCursor_Arrow] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
		_mouseCursors[ImGuiMouseCursor_TextInput] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
		_mouseCursors[ImGuiMouseCursor_ResizeAll] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE);
		_mouseCursors[ImGuiMouseCursor_ResizeNS] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
		_mouseCursors[ImGuiMouseCursor_ResizeEW] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
		_mouseCursors[ImGuiMouseCursor_ResizeNESW] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NESW_RESIZE);
		_mouseCursors[ImGuiMouseCursor_ResizeNWSE] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NWSE_RESIZE);
		_mouseCursors[ImGuiMouseCursor_Hand] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
		_mouseCursors[ImGuiMouseCursor_NotAllowed] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NOT_ALLOWED);

		// Set platform dependent data in viewport
		// Our mouse update function expect PlatformHandle to be filled for the main viewport
		ImGuiViewport* mainViewport = ImGui::GetMainViewport();
		mainViewport->PlatformHandleRaw = nullptr;
		// SDL3 removed SDL_syswm.h; native window handles are read from the window property store
#if defined(DEATH_TARGET_WINDOWS)
		mainViewport->PlatformHandleRaw = SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#elif defined(DEATH_TARGET_APPLE)
		mainViewport->PlatformHandleRaw = SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
#endif

		// From 2.0.5: Set SDL hint to receive mouse click events on window focus, otherwise SDL doesn't emit the event.
		// Without this, when clicking to gain focus, our widgets wouldn't activate even though they showed as hovered.
		// (This is unfortunately a global SDL setting, so enabling it might have a side-effect on your application.
		// It is unlikely to make a difference, but if your app absolutely needs to ignore the initial on-focus click:
		// you can ignore SDL_EVENT_MOUSE_BUTTON_DOWN events coming right after a SDL_WINDOWEVENT_FOCUS_GAINED)
#if defined(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH)
		SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
#endif

		// From 2.0.22: Disable auto-capture, this is preventing drag and drop across multiple windows (see #5710)
#if defined(SDL_HINT_MOUSE_AUTO_CAPTURE)
		SDL_SetHint(SDL_HINT_MOUSE_AUTO_CAPTURE, "0");
#endif

#if defined(IMGUI_HAS_VIEWPORT)
		if (_mouseCanUseGlobalState) {
			io.BackendFlags |= ImGuiBackendFlags_PlatformHasViewports;

			// Register platform interface (will be coupled with a renderer interface)
			pio.Platform_CreateWindow = OnCreateWindow;
			pio.Platform_DestroyWindow = OnDestroyWindow;
			pio.Platform_ShowWindow = OnShowWindow;
			pio.Platform_SetWindowPos = OnSetWindowPos;
			pio.Platform_GetWindowPos = OnGetWindowPos;
			pio.Platform_SetWindowSize = OnSetWindowSize;
			pio.Platform_GetWindowSize = OnGetWindowSize;
			pio.Platform_GetWindowFramebufferScale = OnGetWindowFramebufferScale;
			pio.Platform_SetWindowFocus = OnSetWindowFocus;
			pio.Platform_GetWindowFocus = OnGetWindowFocus;
			pio.Platform_GetWindowMinimized = OnGetWindowMinimized;
			pio.Platform_SetWindowTitle = OnSetWindowTitle;
			pio.Platform_RenderWindow = OnRenderWindow;
			pio.Platform_SwapBuffers = OnSwapBuffers;
			pio.Platform_SetWindowAlpha = OnSetWindowAlpha;
			//pio.Platform_CreateVkSurface = onCreateVkSurface;

			// Register main window handle (which is owned by the main application, not by us)
			// This is mostly for simplicity and consistency, so that our code (e.g., mouse handling etc.) can use same logic for main and secondary viewports.
			ImGuiViewport* mainViewport = ImGui::GetMainViewport();
			ViewportData* vd = IM_NEW(ViewportData)();
			vd->Window = window;
			vd->WindowID = SDL_GetWindowID(window);
			vd->WindowOwned = false;
			vd->GLContext = glContextHandle;
			mainViewport->PlatformUserData = vd;
			mainViewport->PlatformHandle = (void*)(std::intptr_t)vd->WindowID;

#if defined(DEATH_TARGET_WINDOWS)
			HINSTANCE inst = ((HINSTANCE)&__ImageBase);
			windowIcon = (HICON)::LoadImage(inst, L"WINDOW_AUXILIARY_ICON", IMAGE_ICON, ::GetSystemMetrics(SM_CXICON), ::GetSystemMetrics(SM_CYICON), LR_DEFAULTSIZE);
			windowIconSmall = (HICON)::LoadImage(inst, L"WINDOW_AUXILIARY_ICON", IMAGE_ICON, ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), LR_DEFAULTSIZE);
#endif
		}
#endif
	}

	void ImGuiSdlInput::Shutdown()
	{
#if defined(IMGUI_HAS_VIEWPORT)
		ImGui::DestroyPlatformWindows();
#endif

		_window = nullptr;

		// Destroy last known clipboard data
		if (_clipboardTextData)
			SDL_free(_clipboardTextData);
		_clipboardTextData = nullptr;

		// Destroy SDL mouse cursors
		for (ImGuiMouseCursor i = 0; i < ImGuiMouseCursor_COUNT; i++)
			SDL_DestroyCursor(_mouseCursors[i]);
		CloseGamepads();

		ImGuiIO& io = ImGui::GetIO();
		io.BackendPlatformName = nullptr;
		io.BackendFlags &= ~(ImGuiBackendFlags_HasMouseCursors | ImGuiBackendFlags_HasSetMousePos | ImGuiBackendFlags_HasGamepad);

		ImGui::DestroyContext();
	}

	void ImGuiSdlInput::NewFrame()
	{
		ImGuiIO& io = ImGui::GetIO();

		// Setup main viewport size (every frame to accommodate for window resizing)
		GetWindowSizeAndFramebufferScale(_window, nullptr, &io.DisplaySize, &io.DisplayFramebufferScale);

#if defined(IMGUI_HAS_DOCK)
#if !defined(DEATH_TARGET_WINDOWS)
		// Keep polling under Windows to handle changes of work area when resizing taskbar
		if (_wantUpdateMonitors)
#endif
			UpdateMonitors();
#endif

		// Setup time step (we don't use SDL_GetTicks() because it is using millisecond resolution)
		// (Accept SDL_GetPerformanceCounter() not returning a monotonically increasing value. Happens in VMs and Emscripten, see #6189, #6114, #3644)
		static Uint64 frequency = SDL_GetPerformanceFrequency();
		Uint64 currentTime = SDL_GetPerformanceCounter();
		if (currentTime <= _time)
			currentTime = _time + 1;
		io.DeltaTime = _time > 0 ? static_cast<float>((static_cast<double>(currentTime - _time) / frequency)) : static_cast<float>(1.0f / 60.0f);
		_time = currentTime;

		if (_mouseLastLeaveFrame && _mouseLastLeaveFrame >= ImGui::GetFrameCount() && _mouseButtonsDown == 0) {
			_mouseWindowID = 0;
			_mouseLastLeaveFrame = 0;
			io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
		}

		UpdateMouseData();
		UpdateMouseCursor();

		// Update game controllers (if enabled and available)
		UpdateGamepads();
	}

	void ImGuiSdlInput::EndFrame()
	{
#if defined(IMGUI_HAS_VIEWPORT)
		// Update and render additional Platform Windows
		ImGuiIO& io = ImGui::GetIO();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();

			// Restore the OpenGL rendering context to the main window DC, since platform windows might have
			// changed it. Only the OpenGL backend has contexts to juggle - the others (Direct3D 11, Vulkan,
			// software) run on a context-less window, where this would just raise an SDL error.
			ImGuiViewport* mainViewport = ImGui::GetMainViewport();
			ViewportData* mainViewportData = (ViewportData*)mainViewport->PlatformUserData;
			if (mainViewportData != nullptr && mainViewportData->GLContext != nullptr) {
				SDL_GL_MakeCurrent(mainViewportData->Window, mainViewportData->GLContext);
			}
		}
#endif
	}

	// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
	// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application.
	// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application.
	// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
	// If you have multiple SDL events and some of them are not meant to be used by dear imgui, you may need to filter events based on their windowID field.
	bool ImGuiSdlInput::ProcessEvent(const SDL_Event* event)
	{
		if (!_inputEnabled)
			return false;

		ImGuiIO& io = ImGui::GetIO();
		switch (event->type) {
			case SDL_EVENT_MOUSE_MOTION: {
				if (getViewportForWindowID(event->motion.windowID) == nullptr)
					return false;
				ImVec2 mousePos(static_cast<float>(event->motion.x), static_cast<float>(event->motion.y));
#if defined(IMGUI_HAS_VIEWPORT)
				if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
					int windowX, windowY;
					SDL_GetWindowPosition(SDL_GetWindowFromID(event->motion.windowID), &windowX, &windowY);
					mousePos.x += windowX;
					mousePos.y += windowY;
				}
#endif
				io.AddMouseSourceEvent(event->motion.which == SDL_TOUCH_MOUSEID ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
				io.AddMousePosEvent(mousePos.x, mousePos.y);
				return true;
			}
			case SDL_EVENT_MOUSE_WHEEL: {
				if (getViewportForWindowID(event->wheel.windowID) == nullptr)
					return false;
				// SDL3: wheel deltas are always float (preciseX/preciseY were merged into x/y)
				float wheelX = -event->wheel.x;
				const float wheelY = event->wheel.y;
#if defined(DEATH_TARGET_EMSCRIPTEN)
				wheelX /= 100.0f;
#endif
				io.AddMouseSourceEvent(event->wheel.which == SDL_TOUCH_MOUSEID ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
				io.AddMouseWheelEvent(wheelX, wheelY);
				return true;
			}
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP: {
				if (getViewportForWindowID(event->button.windowID) == nullptr)
					return false;
				int mouseButton;
				switch (event->button.button) {
					case SDL_BUTTON_LEFT:
						mouseButton = 0;
						break;
					case SDL_BUTTON_RIGHT:
						mouseButton = 1;
						break;
					case SDL_BUTTON_MIDDLE:
						mouseButton = 2;
						break;
					case SDL_BUTTON_X1:
						mouseButton = 3;
						break;
					case SDL_BUTTON_X2:
						mouseButton = 4;
						break;
					default:
						mouseButton = -1;
						break;
				}
				if (mouseButton == -1) {
					break;
				}

				io.AddMouseSourceEvent(event->wheel.which == SDL_TOUCH_MOUSEID ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
				io.AddMouseButtonEvent(mouseButton, (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN));
				_mouseButtonsDown = (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) ? (_mouseButtonsDown | (1 << mouseButton)) : (_mouseButtonsDown & ~(1 << mouseButton));
				return true;
			}
			case SDL_EVENT_TEXT_INPUT: {
				if (getViewportForWindowID(event->text.windowID) == nullptr)
					return false;
				io.AddInputCharactersUTF8(event->text.text);
				return true;
			}
			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP: {
				if (getViewportForWindowID(event->key.windowID) == nullptr)
					return false;
				// SDL3 removed the nested SDL_Keysym; keycode/scancode/modifiers are fields on the event
				updateKeyModifiers(static_cast<SDL_Keymod>(event->key.mod));
				const ImGuiKey key = sdlKeycodeToImGuiKey(event->key.key);
				io.AddKeyEvent(key, (event->type == SDL_EVENT_KEY_DOWN));
				io.SetKeyEventNativeData(key, event->key.key, event->key.scancode, event->key.scancode);
				return true;
			}
			case SDL_EVENT_DISPLAY_ORIENTATION:
			case SDL_EVENT_DISPLAY_ADDED:
			case SDL_EVENT_DISPLAY_REMOVED:
			case SDL_EVENT_DISPLAY_MOVED:
			case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED: {
				_wantUpdateMonitors = true;
				return true;
			}
			// SDL3 flattened SDL_WINDOWEVENT into individual event types (there is no event->window.event sub-field)
			case SDL_EVENT_WINDOW_MOUSE_ENTER:
				_mouseWindowID = event->window.windowID;
				_mouseLastLeaveFrame = 0;
				return true;
			case SDL_EVENT_WINDOW_MOUSE_LEAVE:
				_mouseLastLeaveFrame = ImGui::GetFrameCount() + 1;
				return true;
			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				io.AddFocusEvent(true);
				return true;
			case SDL_EVENT_WINDOW_FOCUS_LOST:
				io.AddFocusEvent(false);
				return true;
#if defined(IMGUI_HAS_VIEWPORT)
			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				if (ImGuiViewport* viewport = getViewportForWindowID(event->window.windowID)) {
					viewport->PlatformRequestClose = true;
				}
				return true;
			case SDL_EVENT_WINDOW_MOVED:
				if (ImGuiViewport* viewport = getViewportForWindowID(event->window.windowID)) {
					viewport->PlatformRequestMove = true;
				}
				return true;
			case SDL_EVENT_WINDOW_RESIZED:
				if (ImGuiViewport* viewport = getViewportForWindowID(event->window.windowID)) {
					viewport->PlatformRequestResize = true;
				}
				return true;
#endif
			case SDL_EVENT_GAMEPAD_ADDED:
			case SDL_EVENT_GAMEPAD_REMOVED: {
				_wantUpdateGamepadsList = true;
				return true;
			}
		}
		return false;
	}

	const char* ImGuiSdlInput::GetClipboardText(ImGuiContext* ctx)
	{
		if (_clipboardTextData != nullptr) {
			SDL_free(_clipboardTextData);
		}
		_clipboardTextData = SDL_GetClipboardText();
		return _clipboardTextData;
	}

	void ImGuiSdlInput::UpdateMouseData()
	{
		ImGuiIO& io = ImGui::GetIO();

		// We forward mouse input when hovered or captured (via SDL_EVENT_MOUSE_MOTION) or when focused (below)
#if SDL_HAS_CAPTURE_AND_GLOBAL_MOUSE
		// - SDL_CaptureMouse() let the OS know, e.g., that our drags can extend outside of parent boundaries (we want updated position) and shouldn't trigger other operations outside.
		// - Debuggers under Linux tends to leave captured mouse on break, which may be very inconvenient, so to mitigate the issue we wait until mouse has moved to begin capture.
		if (_mouseCanUseGlobalState) {
			bool wantCapture = false;
			for (int buttonN = 0; buttonN < ImGuiMouseButton_COUNT && !wantCapture; buttonN++) {
				if (ImGui::IsMouseDragging(buttonN, 1.0f))
					wantCapture = true;
			}
			SDL_CaptureMouse(wantCapture);
		}

		SDL_Window* focusedWindow = SDL_GetKeyboardFocus();
		const bool isAppFocused = (_window == focusedWindow);
#else
		SDL_Window* focusedWindow = _window;
		const bool isAppFocused = (SDL_GetWindowFlags(_window) & SDL_WINDOW_INPUT_FOCUS) != 0; // Non-windowed systems: single viewport only
#endif

		if (isAppFocused) {
			// (Optional) Set OS mouse position from Dear ImGui if requested (rarely used, only when ImGuiConfigFlags_NavEnableSetMousePos is enabled by user)
			if (io.WantSetMousePos) {
				// SDL3: the warp functions take float coordinates
#if SDL_HAS_CAPTURE_AND_GLOBAL_MOUSE
				if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
					SDL_WarpMouseGlobal(io.MousePos.x, io.MousePos.y);
				else
#endif
					SDL_WarpMouseInWindow(_window, io.MousePos.x, io.MousePos.y);
			}

			// (Optional) Fallback to provide mouse position when focused (SDL_EVENT_MOUSE_MOTION already provides this when hovered or captured)
			// SDL3: relative mouse mode is per-window; the global mouse state reports float coordinates
			const bool isRelativeMouseMode = SDL_GetWindowRelativeMouseMode(_window);
			if (_mouseCanUseGlobalState && _mouseButtonsDown == 0 && !isRelativeMouseMode) {
				float mouseXGlobal = 0.0f, mouseYGlobal = 0.0f;
				SDL_GetGlobalMouseState(&mouseXGlobal, &mouseYGlobal);
				int windowX = 0, windowY = 0;
				SDL_GetWindowPosition(_window, &windowX, &windowY);
#if defined(IMGUI_HAS_VIEWPORT)
				if (!(io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)) {
					SDL_GetWindowPosition(focusedWindow, &windowX, &windowY);
					mouseXGlobal -= static_cast<float>(windowX);
					mouseYGlobal -= static_cast<float>(windowY);
				}
#endif
				io.AddMousePosEvent(mouseXGlobal, mouseYGlobal);
			}
		}

#if defined(IMGUI_HAS_VIEWPORT)
		if (io.BackendFlags & ImGuiBackendFlags_HasMouseHoveredViewport) {
			ImGuiID mouseViewportId = 0;
			if (ImGuiViewport* mouseViewport = getViewportForWindowID(_mouseWindowID)) {
				mouseViewportId = mouseViewport->ID;
			}
			io.AddMouseViewportEvent(mouseViewportId);
		}
#endif
	}

	void ImGuiSdlInput::UpdateMouseCursor()
	{
		ImGuiIO& io = ImGui::GetIO();
		if (io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange) {
			return;
		}

		ImGuiMouseCursor imguiCursor = ImGui::GetMouseCursor();
		if (io.MouseDrawCursor || imguiCursor == ImGuiMouseCursor_None) {
			// Hide OS mouse cursor if imgui is drawing it or if it wants no cursor
			SDL_HideCursor();
		} else {
			// Show OS mouse cursor
			SDL_Cursor* expectedCursor = (_mouseCursors[imguiCursor] ? _mouseCursors[imguiCursor] : _mouseCursors[ImGuiMouseCursor_Arrow]);
			if (_mouseLastCursor != expectedCursor) {
				SDL_SetCursor(expectedCursor); // SDL function doesn't have an early out (see #6113)
				_mouseLastCursor = expectedCursor;
			}
			SDL_ShowCursor();
		}
	}

		// - Apple platforms use FramebufferScale so we always return 1.0f.
	// - Some accessibility applications are declaring virtual monitors with a DPI of 0.0f, see #7902. We preserve this value for caller to handle.
	float ImGuiSdlInput::GetContentScaleForWindow(SDL_Window* window)
	{
		return GetContentScaleForDisplay(static_cast<int>(SDL_GetDisplayForWindow(window)));
	}

	float ImGuiSdlInput::GetContentScaleForDisplay(int displayIndex)
	{
		// SDL3: SDL_GetDisplayDPI was replaced by a single content-scale factor keyed by SDL_DisplayID
		const float contentScale = SDL_GetDisplayContentScale(static_cast<SDL_DisplayID>(displayIndex));
		return (contentScale > 0.0f ? contentScale : 1.0f);
	}

	void ImGuiSdlInput::CloseGamepads()
	{
		if (_gamepadMode != GamepadMode::Manual) {
			for (SDL_Gamepad* gamepad : _gamepads) {
				SDL_CloseGamepad(gamepad);
			}
			_gamepads.resize(0);
		}
	}

	void ImGuiSdlInput::SetGamepadMode(GamepadMode mode, SDL_Gamepad** manualGamepadsArray, unsigned int manualGamepadsCount)
	{
		CloseGamepads();
		if (mode == GamepadMode::Manual) {
			IM_ASSERT(manualGamepadsArray != nullptr && manualGamepadsCount > 0);
			for (unsigned int n = 0; n < manualGamepadsCount; n++) {
				_gamepads.push_back(manualGamepadsArray[n]);
			}
		} else {
			IM_ASSERT(manualGamepadsArray == nullptr && manualGamepadsCount == 0);
			_wantUpdateGamepadsList = true;
		}
		_gamepadMode = mode;
	}

	void ImGuiSdlInput::UpdateGamepads()
	{
		ImGuiIO& io = ImGui::GetIO();

		// Update list of controller(s) to use
		if (_wantUpdateGamepadsList && _gamepadMode != GamepadMode::Manual) {
			CloseGamepads();
			// SDL3 enumerates already-gamepad-capable devices directly (as instance IDs), so no SDL_IsGamepad check
			int gamepadCount = 0;
			SDL_JoystickID* gamepadIds = SDL_GetGamepads(&gamepadCount);
			for (int n = 0; n < gamepadCount; n++) {
				if (SDL_Gamepad* gamepad = SDL_OpenGamepad(gamepadIds[n])) {
					_gamepads.push_back(gamepad);
					if (_gamepadMode == GamepadMode::AutoFirst)
						break;
				}
			}
			SDL_free(gamepadIds);
			_wantUpdateGamepadsList = false;
		}

		// FIXME: Technically feeding gamepad shouldn't depend on this now that they are regular inputs.
		if ((io.ConfigFlags & ImGuiConfigFlags_NavEnableGamepad) == 0)
			return;
		io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
		if (_gamepads.Size == 0)
			return;
		io.BackendFlags |= ImGuiBackendFlags_HasGamepad;

		// No need to call `ImGuiJoyMappedInput()` as the backend is using `SDL_Gamepad`

		// Update gamepad inputs
		// clang-format off
		const int thumbDeadZone = 8000; // SDL_gamecontroller.h suggests using this value.
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadStart, SDL_GAMEPAD_BUTTON_START);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadBack, SDL_GAMEPAD_BUTTON_BACK);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadFaceLeft, SDL_GAMEPAD_BUTTON_WEST);		// Xbox X, PS Square
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadFaceRight, SDL_GAMEPAD_BUTTON_EAST);		// Xbox B, PS Circle
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadFaceUp, SDL_GAMEPAD_BUTTON_NORTH);		// Xbox Y, PS Triangle
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadFaceDown, SDL_GAMEPAD_BUTTON_SOUTH);		// Xbox A, PS Cross
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadDpadLeft, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadDpadRight, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadDpadUp, SDL_GAMEPAD_BUTTON_DPAD_UP);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadDpadDown, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadL1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadR1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadL2, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0.0f, 32767);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadR2, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0.0f, 32767);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadL3, SDL_GAMEPAD_BUTTON_LEFT_STICK);
		updateGamepadButton(_gamepads, io, ImGuiKey_GamepadR3, SDL_GAMEPAD_BUTTON_RIGHT_STICK);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadLStickLeft, SDL_GAMEPAD_AXIS_LEFTX, -thumbDeadZone, -32768);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadLStickRight, SDL_GAMEPAD_AXIS_LEFTX, +thumbDeadZone, +32767);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadLStickUp, SDL_GAMEPAD_AXIS_LEFTY, -thumbDeadZone, -32768);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadLStickDown, SDL_GAMEPAD_AXIS_LEFTY, +thumbDeadZone, +32767);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadRStickLeft, SDL_GAMEPAD_AXIS_RIGHTX, -thumbDeadZone, -32768);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadRStickRight, SDL_GAMEPAD_AXIS_RIGHTX, +thumbDeadZone, +32767);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadRStickUp, SDL_GAMEPAD_AXIS_RIGHTY, -thumbDeadZone, -32768);
		updateGamepadAnalog(_gamepads, io, ImGuiKey_GamepadRStickDown, SDL_GAMEPAD_AXIS_RIGHTY, +thumbDeadZone, +32767);
		// clang-format on
	}

	void ImGuiSdlInput::GetWindowSizeAndFramebufferScale(SDL_Window* window, SDL_Renderer* renderer, ImVec2* outSize, ImVec2* outFramebufferScale)
	{
		int w, h;
		int displayW, displayH;
		SDL_GetWindowSize(window, &w, &h);
		if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)
			w = h = 0;
		// SDL3: unified pixel-size query (SDL_GL_GetDrawableSize / SDL_Vulkan_GetDrawableSize were removed)
		if (renderer != nullptr)
			SDL_GetRenderOutputSize(renderer, &displayW, &displayH);
		else
			SDL_GetWindowSizeInPixels(window, &displayW, &displayH);

		if (outSize != nullptr)
			*outSize = ImVec2(static_cast<float>(w), static_cast<float>(h));
		if (outFramebufferScale != nullptr)
			*outFramebufferScale = (w > 0 && h > 0) ? ImVec2(static_cast<float>(displayW) / w, static_cast<float>(displayH) / h) : ImVec2(1.0f, 1.0f);
	}

#if defined(IMGUI_HAS_DOCK)
	void ImGuiSdlInput::UpdateMonitors()
	{
		ImGuiPlatformIO& pio = ImGui::GetPlatformIO();
		pio.Monitors.resize(0);
		_wantUpdateMonitors = false;
		// SDL3 enumerates displays as opaque SDL_DisplayID values
		int display_count = 0;
		SDL_DisplayID* displays = SDL_GetDisplays(&display_count);
		for (int n = 0; n < display_count; n++) {
			const SDL_DisplayID displayId = displays[n];
			ImGuiPlatformMonitor monitor;
			SDL_Rect r;
			SDL_GetDisplayBounds(displayId, &r);
			monitor.MainPos = monitor.WorkPos = ImVec2((float)r.x, (float)r.y);
			monitor.MainSize = monitor.WorkSize = ImVec2((float)r.w, (float)r.h);
			if (SDL_GetDisplayUsableBounds(displayId, &r) && r.w > 0 && r.h > 0) {
				monitor.WorkPos = ImVec2((float)r.x, (float)r.y);
				monitor.WorkSize = ImVec2((float)r.w, (float)r.h);
			}
			float dpi_scale = GetContentScaleForDisplay((int)displayId);
			if (dpi_scale <= 0.0f)
				continue; // Some accessibility applications are declaring virtual monitors with a DPI of 0, see #7902.
			monitor.DpiScale = dpi_scale;
			monitor.PlatformHandle = (void*)(intptr_t)displayId;
			pio.Monitors.push_back(monitor);
		}
		SDL_free(displays);
	}
#endif

#if defined(IMGUI_HAS_VIEWPORT)
	void* ImGuiSdlInput::GetPlatformWindowHandle(ImGuiViewport* viewport)
	{
		ViewportData* vd = (viewport != nullptr ? (ViewportData*)viewport->PlatformUserData : nullptr);
		return (vd != nullptr ? vd->Window : nullptr);
	}

	void ImGuiSdlInput::OnCreateWindow(ImGuiViewport* viewport)
	{
		ViewportData* vd = new ViewportData();
		viewport->PlatformUserData = vd;

		ImGuiViewport* mainViewport = ImGui::GetMainViewport();
		ViewportData* mainViewportData = (ViewportData*)mainViewport->PlatformUserData;

		// Share GL resources with main context
		bool useOpenGL = (mainViewportData->GLContext != nullptr);
		SDL_GLContext backupContext = nullptr;
		if (useOpenGL) {
			backupContext = SDL_GL_GetCurrentContext();
			SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
			SDL_GL_MakeCurrent(mainViewportData->Window, mainViewportData->GLContext);
		}

		SDL_WindowFlags sdl_flags = 0;
#if defined(WITH_RHI_VULKAN)
		// The renderer creates a VkSurfaceKHR from this window, which SDL only allows on a Vulkan window
		sdl_flags |= (useOpenGL ? SDL_WINDOW_OPENGL : SDL_WINDOW_VULKAN);
#elif defined(WITH_RHI_METAL)
		// The renderer attaches a Metal view to this window, which SDL only allows on a Metal window
		sdl_flags |= (useOpenGL ? SDL_WINDOW_OPENGL : SDL_WINDOW_METAL);
#else
		sdl_flags |= (useOpenGL ? SDL_WINDOW_OPENGL : 0);
#endif
		sdl_flags |= (SDL_GetWindowFlags(_window) & SDL_WINDOW_HIGH_PIXEL_DENSITY);
		sdl_flags |= SDL_WINDOW_HIDDEN;
		sdl_flags |= (viewport->Flags & ImGuiViewportFlags_NoDecoration) ? SDL_WINDOW_BORDERLESS : 0;
		sdl_flags |= (viewport->Flags & ImGuiViewportFlags_NoDecoration) ? 0 : SDL_WINDOW_RESIZABLE;
#if !defined(DEATH_TARGET_WINDOWS)
		// SDL3 removed SDL_WINDOW_SKIP_TASKBAR; SDL_WINDOW_UTILITY keeps the window out of the taskbar
		sdl_flags |= (viewport->Flags & ImGuiViewportFlags_NoTaskBarIcon) ? SDL_WINDOW_UTILITY : 0;
#endif
		sdl_flags |= (viewport->Flags & ImGuiViewportFlags_TopMost) ? SDL_WINDOW_ALWAYS_ON_TOP : 0;
		// SDL3 dropped the x/y parameters from SDL_CreateWindow; the position is applied separately afterwards
		vd->Window = SDL_CreateWindow("ImGui", (int)viewport->Size.x, (int)viewport->Size.y, sdl_flags);
		SDL_SetWindowPosition(vd->Window, (int)viewport->Pos.x, (int)viewport->Pos.y);
		SDL_StartTextInput(vd->Window);
		vd->WindowOwned = true;
		if (useOpenGL) {
			vd->GLContext = SDL_GL_CreateContext(vd->Window);
			SDL_GL_SetSwapInterval(0);
		}
		if (useOpenGL && backupContext) {
			SDL_GL_MakeCurrent(vd->Window, backupContext);
		}

		viewport->PlatformHandle = (void*)(std::intptr_t)SDL_GetWindowID(vd->Window);
		viewport->PlatformHandleRaw = nullptr;
		// SDL3 removed SDL_syswm.h; native window handles come from the window property store
#if defined(DEATH_TARGET_WINDOWS)
		HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(vd->Window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
		viewport->PlatformHandleRaw = (void*)hwnd;
		if (windowIconSmall != NULL)
			::SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)windowIconSmall);
		if (windowIcon != NULL)
			::SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)windowIcon);
#elif defined(DEATH_TARGET_APPLE)
		viewport->PlatformHandleRaw = SDL_GetPointerProperty(SDL_GetWindowProperties(vd->Window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
#endif
	}

	void ImGuiSdlInput::OnDestroyWindow(ImGuiViewport* viewport)
	{
		if (ViewportData* vd = (ViewportData*)viewport->PlatformUserData) {
			if (vd->GLContext && vd->WindowOwned) {
				SDL_GL_DestroyContext(vd->GLContext);
			}
			if (vd->Window && vd->WindowOwned) {
				SDL_DestroyWindow(vd->Window);
			}
			vd->GLContext = nullptr;
			vd->Window = nullptr;
			IM_DELETE(vd);
		}
		viewport->PlatformUserData = nullptr;
		viewport->PlatformHandle = nullptr;
	}

	void ImGuiSdlInput::OnShowWindow(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;

#if defined(DEATH_TARGET_WINDOWS) && !(defined(WINAPI_FAMILY) && ((defined(WINAPI_FAMILY_APP) && WINAPI_FAMILY == WINAPI_FAMILY_APP) || (defined(WINAPI_FAMILY_GAMES) && WINAPI_FAMILY == WINAPI_FAMILY_GAMES)))
		HWND hwnd = (HWND)viewport->PlatformHandleRaw;

		// SDL hack: Hide icon from task bar

		if (viewport->Flags & ImGuiViewportFlags_NoTaskBarIcon) {
			LONG ex_style = ::GetWindowLong(hwnd, GWL_EXSTYLE);
			ex_style &= ~WS_EX_APPWINDOW;
			ex_style |= WS_EX_TOOLWINDOW;
			::SetWindowLong(hwnd, GWL_EXSTYLE, ex_style);
		}
#endif

		SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, (viewport->Flags & ImGuiViewportFlags_NoFocusOnAppearing) ? "0" : "1");

		SDL_ShowWindow(vd->Window);
	}

	ImVec2 ImGuiSdlInput::OnGetWindowPos(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		int x = 0, y = 0;
		SDL_GetWindowPosition(vd->Window, &x, &y);
		return ImVec2((float)x, (float)y);
	}

	void ImGuiSdlInput::OnSetWindowPos(ImGuiViewport* viewport, ImVec2 pos)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		SDL_SetWindowPosition(vd->Window, (int)pos.x, (int)pos.y);
	}

	ImVec2 ImGuiSdlInput::OnGetWindowSize(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		int w = 0, h = 0;
		SDL_GetWindowSize(vd->Window, &w, &h);
		return ImVec2((float)w, (float)h);
	}

	ImVec2 ImGuiSdlInput::OnGetWindowFramebufferScale(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		ImVec2 framebufferScale;
		GetWindowSizeAndFramebufferScale(vd->Window, nullptr, nullptr, &framebufferScale);
		return framebufferScale;
	}

	void ImGuiSdlInput::OnSetWindowSize(ImGuiViewport* viewport, ImVec2 size)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		SDL_SetWindowSize(vd->Window, (int)size.x, (int)size.y);
	}

	void ImGuiSdlInput::OnSetWindowTitle(ImGuiViewport* viewport, const char* title)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		SDL_SetWindowTitle(vd->Window, title);
	}

	void ImGuiSdlInput::OnSetWindowFocus(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		SDL_RaiseWindow(vd->Window);
	}

	bool ImGuiSdlInput::OnGetWindowFocus(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		return (SDL_GetWindowFlags(vd->Window) & SDL_WINDOW_INPUT_FOCUS) != 0;
	}

	bool ImGuiSdlInput::OnGetWindowMinimized(ImGuiViewport* viewport)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		return (SDL_GetWindowFlags(vd->Window) & SDL_WINDOW_MINIMIZED) != 0;
	}

	void ImGuiSdlInput::OnSetWindowAlpha(ImGuiViewport* viewport, float alpha)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		SDL_SetWindowOpacity(vd->Window, alpha);
	}

	void ImGuiSdlInput::OnRenderWindow(ImGuiViewport* viewport, void*)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		if (vd->GLContext) {
			SDL_GL_MakeCurrent(vd->Window, vd->GLContext);
		}
	}

	void ImGuiSdlInput::OnSwapBuffers(ImGuiViewport* viewport, void*)
	{
		ViewportData* vd = (ViewportData*)viewport->PlatformUserData;
		if (vd->GLContext) {
			SDL_GL_MakeCurrent(vd->Window, vd->GLContext);
			SDL_GL_SwapWindow(vd->Window);
		}
	}
#endif
}

#endif
