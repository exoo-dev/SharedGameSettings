// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueBool.h"
#include "SharedGameSettingValueBool_DynamicResolution.generated.h"

/**
 * Dynamic resolution toggle backed by UGameUserSettings.
 *
 * Staged via SetDynamicResolutionEnabled then committed with ApplySettings, which persists to
 * GameUserSettings.ini. Has no visible effect unless the project enables dynamic resolution.
 */
UCLASS(meta = (DisplayName = "Video - Dynamic Resolution"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueBool_DynamicResolution : public USharedGameSettingValueBool
{
	GENERATED_BODY()

public:
	//~ Begin USharedGameSettingValueBool
	virtual bool GetValue_Implementation() const override;
	virtual void SetValue_Implementation(bool bNewValue) override;
	//~ End USharedGameSettingValueBool

	//~ Begin USharedGameSetting
	virtual void ApplySetting_Implementation() override;
	//~ End USharedGameSetting
};
