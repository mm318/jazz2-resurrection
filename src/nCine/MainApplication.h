#pragma once

#include "Application.h"

namespace nCine
{
	/** @brief Native argument type, `wchar_t*` on Windows, otherwise `char*` */
#if defined(DEATH_TARGET_WINDOWS)
	typedef wchar_t* NativeArgument;
#else
	typedef char* NativeArgument;
#endif

	/**
		@brief Main entry point and event loop driver for standard (desktop) applications
		
		Concrete @ref Application subclass that initializes the engine, runs the game loop and processes
		platform events using SDL3.
	*/
	class MainApplication : public Application
	{
	public:
		/** @brief Entry point to be called from the `main()`/`wWinMain()` function; returns the process exit code */
		static int Run(CreateAppEventHandlerDelegate createAppEventHandler, int argc, NativeArgument* argv);

		void Quit() override;

		bool EnablePlayStationExtendedSupport(bool enable) override;
		String GetUserName() override;
		bool OpenUrl(StringView url) override;

		bool CanShowScreenKeyboard() override;
		bool IsScreenKeyboardVisible() override;
		std::int32_t GetScreenKeyboardInset() override;
		bool ToggleScreenKeyboard() override;
		bool ShowScreenKeyboard(Containers::StringView initialText = {},
			Containers::Function<void(Containers::StringView)>&& onCompleted = {}) override;
		bool HideScreenKeyboard() override;

	private:
		bool _wasSuspended;

		/** @brief Must be called at the beginning to initialize the application */
		void Init(CreateAppEventHandlerDelegate createAppEventHandler, int argc, NativeArgument* argv);
		/** @brief Must be called continuously to keep the application running */
		void ProcessStep();
		/** @brief Processes events inside the game loop */
		void ProcessEvents();
#if defined(DEATH_TARGET_EMSCRIPTEN)
		static void EmscriptenStep();
#endif

		MainApplication()
			: Application(),
			  _wasSuspended(false)
		{
		}

		~MainApplication() = default;

		MainApplication(const MainApplication&) = delete;
		MainApplication& operator=(const MainApplication&) = delete;

		friend Application& theApplication();
	};

	/** @brief Returns the singleton application instance */
	Application& theApplication();

}
