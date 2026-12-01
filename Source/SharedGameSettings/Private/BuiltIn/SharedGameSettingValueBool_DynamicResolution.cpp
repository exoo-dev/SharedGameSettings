// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueBool_DynamicResolution.h"

#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueBool_DynamicResolution)

bool USharedGameSettingValueBool_DynamicResolution::GetValue_Implementation() const
{
	if (const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		return Settings->IsDynamicResolutionEnabled();
	}
	return bDefaultValue;
}

void USharedGameSettingValueBool_DynamicResolution::SetValue_Implementation(bool bNewValue)
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->SetDynamicResolutionEnabled(bNewValue);
		Settings->ApplySettings(false);
	}
}

void USharedGameSettingValueBool_DynamicResolution::ApplySetting_Implementation()
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}
