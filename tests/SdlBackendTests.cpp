#include "nCine/Audio/Backends/SDL/SdlAudioDevice.h"
#include "nCine/Backends/SdlInputManager.h"

#include <SDL3/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <vector>

static void Check(bool condition, const char* message)
{
	if (!condition) {
		std::fprintf(stderr, "%s: %s\n", message, SDL_GetError());
		std::exit(EXIT_FAILURE);
	}
}

int main()
{
	using namespace nCine;
	using namespace nCine::Backends;
	Check(SdlKeys::KeySymValueToEnum(SDLK_A) == Keys::A, "Letter key mapping failed");
	Check(SdlKeys::EnumToKeysValue(Keys::Quote) == SDLK_APOSTROPHE, "Quote key mapping failed");
	Check(SdlKeys::EnumToKeysValue(Keys::Backquote) == SDLK_GRAVE, "Grave key mapping failed");
	Check(SdlKeys::KeyModMaskToEnumMask(SDL_KMOD_LCTRL | SDL_KMOD_RSHIFT) ==
		(KeyMod::LCtrl | KeyMod::RShift), "Modifier mapping failed");

	SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
	{
		SdlAudioDevice device;
		Check(device.IsValid(), "Cannot open dummy playback stream");
		Check(device.GetNativeFrequency() == 44100, "Mixer input rate changed");
		{
			SdlAudioDevice other;
			Check(other.IsValid(), "Cannot open a second playback stream");
		}
		Check(SDL_WasInit(SDL_INIT_AUDIO) != 0, "Destroying a stream shut down another device's subsystem");

		const auto buffer = device.CreateBuffer(IAudioDevice::BufferUsage::Static);
		std::vector<std::int16_t> samples(22050, 1000);
		Check(device.UploadBuffer(buffer, IAudioDevice::BufferFormat::Mono16, samples.data(),
			static_cast<std::int32_t>(samples.size() * sizeof(samples[0])), 22050), "PCM upload failed");
		device.SetSourceBuffer(1, buffer);
		device.PlaySource(1);
		device.SuspendDevice();
		device.ResumeDevice();
		const auto offset = device.GetSourceSampleOffset(1);
		Check(offset > 0 && offset < static_cast<std::int32_t>(samples.size()), "Stream did not mix resampled audio");
		device.SuspendDevice();
		device.UpdatePlayers();
		Check(device.GetSourceSampleOffset(1) == offset, "Suspended playback advanced");
		device.ResumeDevice();
		Check(device.GetSourceSampleOffset(1) > offset, "Playback did not resume");
		device.StopSource(1);
		device.DeleteBuffer(buffer);
	}
	Check(SDL_WasInit(SDL_INIT_AUDIO) == 0, "Audio subsystem leaked");

	SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "nonexistent-test-driver");
	{
		SdlAudioDevice device;
		Check(!device.IsValid(), "Invalid audio driver unexpectedly initialized");
		device.SuspendDevice();
		device.ResumeDevice();
		device.UpdatePlayers();
	}
	Check(SDL_WasInit(SDL_INIT_AUDIO) == 0, "Failed initialization leaked the audio subsystem");
	std::puts("SDL3 key mappings and audio playback lifecycle checks passed.");
}
