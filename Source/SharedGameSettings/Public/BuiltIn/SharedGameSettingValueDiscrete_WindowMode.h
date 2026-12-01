// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_Display.h"
#include "SharedGameSettingValueDiscrete_WindowMode.generated.h"

/**
 * Window mode setting backed by UGameUserSettings: Fullscreen, Borderless or Windowed.
 * Fullscreen and Borderless both apply WindowedFullscreen; the choice between them is saved to the preferences store.
 */
UCLASS(meta = (DisplayName = "Video - Window Mode"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_WindowMode : public USharedGameSettingValueDiscrete_Display
{
	GENERATED_BODY()

public:
	/** Option index applied by ResetToDefault (0 = Fullscreen, 1 = Borderless, 2 = Windowed). */
	UPROPERTY(EditDefaultsOnly, Category = "Window Mode")
	int32 DefaultIndex = 1;

	/** Window mode of the staged or current selection; Fullscreen stands for the Fullscreen choice. */
	EWindowMode::Type GetDisplayWindowMode() const;

	/** Records which choice the display group applied, as the engine can't tell Fullscreen from Borderless. */
	void SetAppliedWindowMode(EWindowMode::Type WindowMode);

	/** Keeps the Fullscreen/Borderless choice alongside the engine's confirmed video mode. */
	void ConfirmAppliedWindowMode();

	/** Restores the confirmed Fullscreen/Borderless choice. */
	void RevertAppliedWindowMode();

	//~ Begin USharedGameSettingValueDiscrete
	virtual int32 GetSelectedIndex_Implementation() const override;
	virtual TArray<FText> GetOptions_Implementation() const override;
	virtual int32 GetDefaultIndex_Implementation() const override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSettingValueDiscrete

private:
	/** Fullscreen rather than Borderless was applied last. */
	bool bIsFullscreenApplied = false;
	bool bIsFullscreenConfirmed = false;
};
