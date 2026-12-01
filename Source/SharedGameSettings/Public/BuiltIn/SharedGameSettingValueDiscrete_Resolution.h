// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_Display.h"
#include "SharedGameSettingValueDiscrete_Resolution.generated.h"

/**
 * Screen resolution setting backed by UGameUserSettings.
 * Options follow the staged monitor, window mode and aspect ratio; Borderless offers only the monitor's size.
 */
UCLASS(meta = (DisplayName = "Video - Resolution"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_Resolution : public USharedGameSettingValueDiscrete_Display
{
	GENERATED_BODY()

public:
	/** Resolution of the staged or current selection. */
	FIntPoint GetDisplayResolution() const;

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
	TArray<FIntPoint> GetResolutionOptions() const;
};
