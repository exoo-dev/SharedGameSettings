// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_Display.h"
#include "SharedGameSettingValueDiscrete_AspectRatio.generated.h"

/**
 * Aspect ratio setting that filters the Resolution options and stores nothing itself.
 * Options are the allowed aspect ratios; the current one is the resolution's, or the monitor's in Borderless.
 */
UCLASS(meta = (DisplayName = "Video - Aspect Ratio"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_AspectRatio : public USharedGameSettingValueDiscrete_Display
{
	GENERATED_BODY()

public:
	/** Aspect ratio of the staged or current selection. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	ESharedAspectRatio GetDisplayAspectRatio() const;

	//~ Begin USharedGameSettingValueDiscrete
	virtual int32 GetSelectedIndex_Implementation() const override;
	virtual TArray<FText> GetOptions_Implementation() const override;
	virtual int32 GetDefaultIndex_Implementation() const override;
	//~ End USharedGameSettingValueDiscrete

	//~ Begin USharedGameSetting
	virtual bool IsEditable_Implementation(FText& OutDisabledReason) const override;
	//~ End USharedGameSetting

protected:
	//~ Begin USharedGameSettingValueDiscrete_Display
	virtual bool DependsOn(const USharedGameSettingValueDiscrete_Display* Setting) const override;
	//~ End USharedGameSettingValueDiscrete_Display

private:
	/** The ratio implied by the other display values: the monitor's when it decides (see FollowsMonitor), else the resolution's. */
	ESharedAspectRatio GetCurrentAspectRatio() const;
};
