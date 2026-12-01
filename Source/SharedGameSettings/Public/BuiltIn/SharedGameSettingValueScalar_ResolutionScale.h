// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueScalar.h"
#include "SharedGameSettingValueScalar_ResolutionScale.generated.h"

/**
 * Render resolution scale backed by UGameUserSettings, as a normalized 0-1 value (1 = 100%).
 *
 * Staged via SetResolutionScaleNormalized then committed with ApplySettings, which persists to
 * GameUserSettings.ini. Keep MinValue above 0: the engine treats 0 as "use the project default".
 */
UCLASS(meta = (DisplayName = "Video - Resolution Scale"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueScalar_ResolutionScale : public USharedGameSettingValueScalar
{
	GENERATED_BODY()

public:
	USharedGameSettingValueScalar_ResolutionScale();

	//~ Begin USharedGameSettingValueScalar
	virtual float GetValue_Implementation() const override;
	virtual void SetValue_Implementation(float NewValue) override;
	//~ End USharedGameSettingValueScalar

	//~ Begin USharedGameSetting
	virtual void ApplySetting_Implementation() override;
	//~ End USharedGameSetting
};
