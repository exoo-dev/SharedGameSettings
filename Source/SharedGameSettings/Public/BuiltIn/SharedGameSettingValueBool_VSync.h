// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueBool.h"
#include "SharedGameSettingValueBool_VSync.generated.h"

/**
 * Vertical sync toggle backed by UGameUserSettings.
 *
 * Staged via SetVSyncEnabled then committed with ApplySettings, which persists to
 * GameUserSettings.ini.
 */
UCLASS(meta = (DisplayName = "Video - VSync"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueBool_VSync : public USharedGameSettingValueBool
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
