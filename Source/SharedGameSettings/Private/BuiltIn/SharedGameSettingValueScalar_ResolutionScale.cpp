// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueScalar_ResolutionScale.h"

#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueScalar_ResolutionScale)

USharedGameSettingValueScalar_ResolutionScale::USharedGameSettingValueScalar_ResolutionScale()
{
	MinValue = 0.5f;
	MaxValue = 1.0f;
	StepSize = 0.05f;
	DefaultValue = 1.0f;
}

float USharedGameSettingValueScalar_ResolutionScale::GetValue_Implementation() const
{
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return DefaultValue;
	}

	float CurrentScaleNormalized = 0.0f;
	float CurrentScaleValue = 0.0f;
	float MinScaleValue = 0.0f;
	float MaxScaleValue = 0.0f;
	Settings->GetResolutionScaleInformationEx(CurrentScaleNormalized, CurrentScaleValue, MinScaleValue, MaxScaleValue);

	// A stored scale of 0 means the engine falls back to the project's default screen percentage,
	// which has no slider position of its own.
	if (CurrentScaleValue <= 0.0f)
	{
		return DefaultValue;
	}
	return CurrentScaleNormalized;
}

void USharedGameSettingValueScalar_ResolutionScale::SetValue_Implementation(float NewValue)
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->SetResolutionScaleNormalized(FMath::Clamp(NewValue, MinValue, MaxValue));
		Settings->ApplySettings(false);
	}
}

void USharedGameSettingValueScalar_ResolutionScale::ApplySetting_Implementation()
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}
