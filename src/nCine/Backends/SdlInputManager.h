#pragma once

#include "../Input/IInputManager.h"

#include <Containers/SmallVector.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>

using namespace Death::Containers;

namespace nCine::Backends
{
	/**
		@brief Utility functions to convert between engine key enumerations and SDL3 ones
	*/
	class SdlKeys
	{
	public:
		static Keys KeySymValueToEnum(int keysym);
		static int KeyModMaskToEnumMask(int keymod);
		static int EnumToKeysValue(Keys keysym);
		static int EnumToScancode(Keys keysym);
	};

	/**
		@brief Information about SDL3 mouse state
	*/
	class SdlMouseState : public MouseState
	{
	public:
		SdlMouseState();

		bool IsButtonDown(MouseButton button) const override;

	private:
		unsigned int _buttons;

		friend class SdlInputManager;
	};

	/**
		@brief Information about an SDL3 scroll event
	*/
	class SdlScrollEvent : public ScrollEvent
	{
	public:
		SdlScrollEvent()
		{
		}

		friend class SdlInputManager;
	};

	/**
		@brief Information about SDL3 keyboard state
	*/
	class SdlKeyboardState : public KeyboardState
	{
	public:
		SdlKeyboardState()
		{
			_keyState = SDL_GetKeyboardState(nullptr);
		}

		inline bool IsKeyDown(Keys key) const override
		{
			const std::int32_t sdlKey = SdlKeys::EnumToScancode(key);
			if (sdlKey == SDL_SCANCODE_UNKNOWN) {
				return false;
			} else {
				return _keyState[sdlKey] != 0;
			}
		}

		friend class SdlInputManager;

	private:
		// SDL3: SDL_GetKeyboardState returns a const bool array
		const bool* _keyState;
	};

	/**
		@brief Information about SDL3 joystick state
	*/
	class SdlJoystickState : public JoystickState
	{
	public:
		SdlJoystickState()
			: _sdlJoystick(nullptr)
		{
		}

		/** @brief Maximum absolute value reported by a joystick axis */
		static constexpr short int MaxAxisValue = 32767;

		bool IsButtonPressed(int buttonId) const override;
		unsigned char GetHatState(int hatId) const override;
		float GetAxisValue(int axisId) const override;

	private:
		SDL_Joystick* _sdlJoystick;

		friend class SdlInputManager;
	};

	/**
		@brief SDL3-based input manager
		
		Parses and dispatches SDL3 input events for keyboard, mouse, touch and joysticks.
	*/
	class SdlInputManager : public IInputManager
	{
	public:
		/** @brief The constructor takes care of opening available joysticks */
		SdlInputManager();
		/** @brief The destructor releases every opened joystick */
		~SdlInputManager();

		/** @brief Returns `true` if the application should quit in response to a quit request */
		static bool ShouldQuitOnRequest();
		/**
		 * @brief Parses a single SDL3 event and dispatches it to the registered input handler
		 *
		 * @param event		SDL3 event to process
		 */
		static void ParseEvent(const SDL_Event& event);

		inline const MouseState& GetMouseState() const override
		{
			// SDL3: SDL_GetMouseState reports the cursor position as float
			float mouseX = 0.0f, mouseY = 0.0f;
			_mouseState._buttons = SDL_GetMouseState(&mouseX, &mouseY);
			_mouseState.X = static_cast<int>(mouseX);
			_mouseState.Y = static_cast<int>(mouseY);
			return _mouseState;
		}

		inline const KeyboardState& GetKeyboardState() const override
		{
			return _keyboardState;
		}

		String GetClipboardText() const override;
		bool SetClipboardText(StringView text) override;
		StringView GetKeyName(Keys key) const override;

		bool IsJoyPresent(int joyId) const override;
		const char* GetJoyName(int joyId) const override;
		const JoystickGuid GetJoyGuid(int joyId) const override;
		int GetJoyButtonCount(int joyId) const override;
		int GetJoyHatCount(int joyId) const override;
		int GetJoyAxisCount(int joyId) const override;
		const JoystickState& GetJoystickState(int joyId) const override;
		bool JoystickRumble(int joyId, float lowFreqIntensity, float highFreqIntensity, uint32_t durationMs) override;
		bool JoystickRumbleTriggers(int joyId, float left, float right, uint32_t durationMs) override;

		void SetCursor(Cursor cursor) override;

	private:
		static constexpr int MaxNumJoysticks = 16;

		static TouchEvent _touchEvent;
		static SdlMouseState _mouseState;
		static MouseEvent _mouseEvent;
		static SdlScrollEvent _scrollEvent;
		static SdlKeyboardState _keyboardState;
		static KeyboardEvent _keyboardEvent;
		static TextInputEvent _textInputEvent;

		static SDL_Joystick* _sdlJoysticks[MaxNumJoysticks];
		static SmallVector<SdlJoystickState, MaxNumJoysticks> _joystickStates;
		static JoyButtonEvent _joyButtonEvent;
		static JoyHatEvent _joyHatEvent;
		static JoyAxisEvent _joyAxisEvent;
		static JoyConnectionEvent _joyConnectionEvent;

		static char _joyGuidString[33];

		/** @brief Deleted copy constructor */
		SdlInputManager(const SdlInputManager&) = delete;
		/** @brief Deleted assignment operator */
		SdlInputManager& operator=(const SdlInputManager&) = delete;

		static void HandleJoyDeviceEvent(const SDL_Event& event);
		static int JoyInstanceIdToDeviceIndex(SDL_JoystickID instanceId);
	};
}
