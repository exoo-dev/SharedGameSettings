// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_Display.h"
#include "SharedGameSettingValueDiscrete_DisplayScreen.generated.h"

/**
 * Monitor setting backed by UGameUserSettings, with one option per connected display.
 * A newly picked monitor resets the aspect ratio and resolution to the monitor's own.
 */
UCLASS(meta = (DisplayName = "Video - Display Screen"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_DisplayScreen : public USharedGameSettingValueDiscrete_Display
{
	GENERATED_BODY()

public:
	//~ Begin USharedGameSettingValueDiscrete
	virtual int32 GetSelectedIndex_Implementation() const override;
	virtual TArray<FText> GetOptions_Implementation() const override;
	virtual int32 GetDefaultIndex_Implementation() const override;
	//~ End USharedGameSettingValueDiscrete
};
