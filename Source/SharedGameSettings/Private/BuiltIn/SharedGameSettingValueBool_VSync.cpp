// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueBool_VSync.h"

#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueBool_VSync)

bool USharedGameSettingValueBool_VSync::GetValue_Implementation() const
{
	if (const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		return Settings->IsVSyncEnabled();
	}
	return bDefaultValue;
}

void USharedGameSettingValueBool_VSync::SetValue_Implementation(bool bNewValue)
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->SetVSyncEnabled(bNewValue);
		Settings->ApplySettings(false);
	}
}

void USharedGameSettingValueBool_VSync::ApplySetting_Implementation()
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}
