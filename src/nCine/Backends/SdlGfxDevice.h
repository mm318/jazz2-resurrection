#pragma once

#include "../Primitives/Vector2.h"
#include "../Graphics/IGfxDevice.h"
#include "../Graphics/DisplayMode.h"

#include <SDL3/SDL.h>

namespace nCine::Backends
{
	/**
		@brief SDL3-based graphics device
		
		Manages the application window and OpenGL context using the SDL3 library.
	*/
	class SdlGfxDevice : public IGfxDevice
	{
	public:
		SdlGfxDevice(const WindowMode& windowMode, const ContextInfo& contextInfo, const DisplayMode& displayMode);
		~SdlGfxDevice() override;

		void SetSwapInterval(int interval) override;

		void SetResolution(bool fullscreen, int width = 0, int height = 0) override;

		void Update() override;

		void SetWindowPosition(int x, int y) override;
		void SetWindowSize(int width, int height) override;
		void SetDrawableSize(int width, int height) override;

		void SetWindowTitle(StringView windowTitle) override;
		void SetWindowIcon(StringView windowIconFilename) override;

		const Vector2i GetWindowPosition() const override;

		void FlashWindow() const override;

		unsigned int GetWindowMonitorIndex() const override;

		const VideoMode& GetCurrentVideoMode(unsigned int monitorIndex) const override;
		bool SetVideoMode(unsigned int modeIndex) override;

		/**
		 * @brief Returns `true` if the specified window ID refers to the main window
		 *
		 * @param windowId	SDL3 window identifier to compare against the main window
		 */
		static inline bool IsMainWindow(std::uint32_t windowId)
		{
			SDL_Window* windowHandle = SDL_GetWindowFromID(windowId);
			return (windowHandle == _windowHandle);
		}

		/** @brief Returns the SDL3 handle of the main window */
		static inline SDL_Window* GetWindowHandle()
		{
			return _windowHandle;
		}

		/** @brief Returns the SDL3 OpenGL context handle */
		static inline SDL_GLContext GetGlContextHandle()
		{
			return _glContextHandle;
		}

		/**
		 * @brief Queries a window's drawable size in pixels
		 *
		 * Uses @p fallbackWidth / @p fallbackHeight when the query returns a non-positive size.
		 */
		static void QueryDrawableSize(SDL_Window* windowHandle, int fallbackWidth, int fallbackHeight, int& width, int& height);

#if defined(NCINE_HAS_AUXILIARY_WINDOWS) || defined(DOXYGEN_GENERATING_OUTPUT)
		bool SupportsAuxiliaryWindows() const override;
		std::unique_ptr<AuxiliaryWindow> CreateAuxiliaryWindow(const AuxiliaryWindowDesc& desc) override;
		bool GetGlobalMousePosition(Vector2i& position) const override;
		float GetWindowContentScale() const override;
		bool GetGlobalMouseButtons(std::uint32_t& buttons) const override;
		bool GetDesktopWorkArea(Vector2i point, Recti& area) const override;

		/** @brief Returns `true` if the SDL window ID is one of the auxiliary windows of the application, see @ref CreateAuxiliaryWindow() */
		static bool IsAuxiliaryWindow(std::uint32_t windowId);
		/**
		 * @brief Converts a position over a window of the application to one relative to the main window
		 *
		 * A position over an auxiliary window can be outside of the main window then. A position over the main window
		 * stays as it is.
		 */
		static Vector2i ToMainWindowPosition(std::uint32_t windowId, Vector2i position);
#else
		static bool IsAuxiliaryWindow(std::uint32_t windowId)
		{
			return false;
		}
		static Vector2i ToMainWindowPosition(std::uint32_t windowId, Vector2i position)
		{
			return position;
		}
#endif
		/** @brief Returns `true` if the SDL window ID is the main window or an auxiliary window of the application */
		static bool IsOwnWindow(std::uint32_t windowId)
		{
			return (IsMainWindow(windowId) || IsAuxiliaryWindow(windowId));
		}

		/**
		 * @brief Follows a fullscreen change of the main window that the window system reports
		 *
		 * Only a change of the reported state is taken over, so a request still pending in the window system
		 * is not undone by an event that arrives before it was confirmed.
		 */
		void SyncFullscreenState();

	protected:
		void SetResolutionInternal(int width, int height) override;

		void UpdateMonitors() override;

	private:
		/** @brief SDL3 window handle */
		static SDL_Window* _windowHandle;
		/** @brief SDL3 OpenGL context handle */
		static SDL_GLContext _glContextHandle;
		/** @brief Fullscreen state of the main window as the window system last reported it (see @ref SyncFullscreenState()) */
		bool _isWindowFullscreen = false;

		/** @brief Deleted copy constructor */
		SdlGfxDevice(const SdlGfxDevice&) = delete;
		/** @brief Deleted assignment operator */
		SdlGfxDevice& operator=(const SdlGfxDevice&) = delete;

		/** @brief Initializes the SDL3 video subsystem */
		void InitGraphics();
		/** @brief Initializes the OpenGL graphics context */
		void InitDevice(int windowPosX, int windowPosY, bool isResizable);

		void ConvertVideoModeInfo(const SDL_DisplayMode& sdlVideoMode, IGfxDevice::VideoMode& videoMode) const;

		friend class SdlInputManager;
	};
}
