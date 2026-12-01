// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueDiscrete.h"
#include "GenericPlatform/GenericWindowDefinition.h"
#include "Utils/SharedResolutionUtils.h"
#include "SharedGameSettingValueDiscrete_Display.generated.h"

/**
 * Base of the monitor, window mode, aspect ratio and resolution settings, which only make sense together.
 * They build their options from each other's staged values, and any write applies them all at once.
 */
UCLASS(Abstract)
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_Display : public USharedGameSettingValueDiscrete
{
	GENERATED_BODY()

public:
	//~ Begin USharedGameSettingValueDiscrete
	virtual void SetSelectedIndex_Implementation(int32 Index) override;
	//~ End USharedGameSettingValueDiscrete

	//~ Begin USharedGameSetting
	virtual void ApplySetting_Implementation() override;
	//~ End USharedGameSetting

protected:
	//~ Begin USharedGameSetting
	virtual void OnInitialized() override;
	//~ End USharedGameSetting

	/** True when a staged change to that display setting makes this setting's staged pick stale. */
	virtual bool DependsOn(const USharedGameSettingValueDiscrete_Display* Setting) const { return false; }

	//~ Staged-or-current display values. A display setting missing from the registry falls back to the current value.
	//~ The window mode is the player's choice: Fullscreen is applied as WindowedFullscreen.
	int32 GetDisplayedMonitorIndex() const;
	EWindowMode::Type GetDisplayedWindowMode() const;
	TOptional<ESharedAspectRatio> GetDisplayedAspectRatio() const;
	FIntPoint GetDisplayedResolution() const;

	/** True while a different monitor is staged. */
	bool IsMonitorChangeStaged() const;

	/** True when the monitor sets the aspect ratio and resolution: Borderless, a newly picked monitor, or entering Fullscreen. */
	bool FollowsMonitor() const;

private:
	/** Writes the display values to UGameUserSettings and applies them now. */
	void RequestDisplayApply();

	/** This setting and the other registered display settings. */
	TArray<USharedGameSettingValueDiscrete_Display*, TInlineAllocator<4>> GetDisplaySettings();

	void NotifyDisplaySettings(ESharedGameSettingChangeReason Reason);

	UFUNCTION()
	void HandleAnySettingChanged(USharedGameSetting* ChangedSetting, ESharedGameSettingChangeReason Reason);
};
