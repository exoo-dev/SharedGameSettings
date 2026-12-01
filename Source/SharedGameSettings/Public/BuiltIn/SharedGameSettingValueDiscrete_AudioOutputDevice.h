// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueDiscrete.h"
#include "SharedGameSettingValueDiscrete_AudioOutputDevice.generated.h"

/**
 * Audio output device setting: System Default followed by the active output devices.
 * Saves the device ID to the preferences store itself, as the engine doesn't keep one; leave bIsUserPreference off.
 */
UCLASS(meta = (DisplayName = "Audio - Output Device"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_AudioOutputDevice : public USharedGameSettingValueDiscrete
{
	GENERATED_BODY()

public:
	//~ Begin USharedGameSettingValueDiscrete
	virtual int32 GetSelectedIndex_Implementation() const override;
	virtual void SetSelectedIndex_Implementation(int32 Index) override;
	virtual TArray<FText> GetOptions_Implementation() const override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSettingValueDiscrete

private:
	/** Active output devices as (ID, name) pairs. */
	TArray<TPair<FString, FString>> GetOutputDevices() const;

	/** Swaps the main audio device to DeviceId; empty follows the system default. */
	void SwapOutputDevice(const FString& DeviceId) const;

	/** Picked device ID; empty follows the system default. */
	FString SelectedDeviceId;
};
