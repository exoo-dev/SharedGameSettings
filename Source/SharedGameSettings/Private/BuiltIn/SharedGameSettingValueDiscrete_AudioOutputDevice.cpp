// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_AudioOutputDevice.h"

#include "AudioMixerDevice.h"
#include "Engine/Engine.h"
#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_AudioOutputDevice)

#define LOCTEXT_NAMESPACE "SharedSettings"

namespace SharedSettingsAudioOutputDevice
{
	/** The main audio device's platform; players have no world yet when preferences load. */
	static Audio::IAudioMixerPlatformInterface* GetMixerPlatform()
	{
		const Audio::FMixerDevice* MixerDevice = GEngine ? static_cast<Audio::FMixerDevice*>(GEngine->GetMainAudioDeviceRaw()) : nullptr;
		return MixerDevice ? MixerDevice->GetAudioMixerPlatform() : nullptr;
	}
}

TArray<TPair<FString, FString>> USharedGameSettingValueDiscrete_AudioOutputDevice::GetOutputDevices() const
{
	TArray<TPair<FString, FString>> Devices;
	const Audio::IAudioMixerPlatformInterface* MixerPlatform = SharedSettingsAudioOutputDevice::GetMixerPlatform();
	// The device cache is thread-safe; without it the list can only be read on the audio thread.
	if (const Audio::IAudioPlatformDeviceInfoCache* DeviceCache = MixerPlatform ? MixerPlatform->GetDeviceInfoCache() : nullptr)
	{
		for (const Audio::FAudioPlatformDeviceInfo& Device : DeviceCache->GetAllActiveOutputDevices())
		{
			Devices.Emplace(Device.DeviceId, Device.Name);
		}
	}
	return Devices;
}

void USharedGameSettingValueDiscrete_AudioOutputDevice::SwapOutputDevice(const FString& DeviceId) const
{
	if (Audio::IAudioMixerPlatformInterface* MixerPlatform = SharedSettingsAudioOutputDevice::GetMixerPlatform())
	{
		MixerPlatform->RequestDeviceSwap(DeviceId, /*bInForce*/ false, TEXT("SharedGameSettings output device setting"));
	}
}

int32 USharedGameSettingValueDiscrete_AudioOutputDevice::GetSelectedIndex_Implementation() const
{
	// A missing device shows as System Default, which is what the engine falls back to.
	const int32 DeviceIndex = GetOutputDevices().IndexOfByPredicate([this](const TPair<FString, FString>& Device) { return Device.Key == SelectedDeviceId; });
	return SelectedDeviceId.IsEmpty() || DeviceIndex == INDEX_NONE ? 0 : DeviceIndex + 1;
}

void USharedGameSettingValueDiscrete_AudioOutputDevice::SetSelectedIndex_Implementation(int32 Index)
{
	const TArray<TPair<FString, FString>> Devices = GetOutputDevices();
	if (Index < 0 || Index > Devices.Num())
	{
		return;
	}

	SelectedDeviceId = Index == 0 ? FString() : Devices[Index - 1].Key;
	SwapOutputDevice(SelectedDeviceId);
	if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
	{
		Preferences->SetString(GetPreferenceKey(), SelectedDeviceId);
	}
}

TArray<FText> USharedGameSettingValueDiscrete_AudioOutputDevice::GetOptions_Implementation() const
{
	TArray<FText> Options = { LOCTEXT("AudioOutputDeviceDefault", "System Default") };
	for (const TPair<FString, FString>& Device : GetOutputDevices())
	{
		Options.Add(FText::FromString(Device.Value));
	}
	return Options;
}

void USharedGameSettingValueDiscrete_AudioOutputDevice::LoadFromPreferences()
{
	const USharedUserPreferencesSubsystem* Preferences = GetPreferences();
	SelectedDeviceId = Preferences ? Preferences->GetString(GetPreferenceKey()) : FString();
	if (!SelectedDeviceId.IsEmpty())
	{
		SwapOutputDevice(SelectedDeviceId);
		NotifyChanged(ESharedGameSettingChangeReason::Loaded);
	}
}

#undef LOCTEXT_NAMESPACE
