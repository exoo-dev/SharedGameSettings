// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSettingValueBool.h"

#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueBool)

void USharedGameSettingValueBool::EditValue(bool bValue, bool bIsReset)
{
	if (bRequiresApply)
	{
		PendingValue = bValue;
		NotifyChanged(bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Edited);
	}
	else
	{
		CommitValue(bValue, bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueBool::ApplyPendingChange()
{
	if (PendingValue.IsSet())
	{
		const bool bValue = PendingValue.GetValue();
		PendingValue.Reset();
		CommitValue(bValue, ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueBool::RevertPendingChange()
{
	if (PendingValue.IsSet())
	{
		PendingValue.Reset();
		NotifyChanged(ESharedGameSettingChangeReason::Reverted);
	}
}

void USharedGameSettingValueBool::CommitValue(bool bValue, ESharedGameSettingChangeReason Reason)
{
	SetValue(bValue);

	if (bIsUserPreference)
	{
		if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
		{
			Preferences->SetBool(GetPreferenceKey(), bValue);
		}
	}

	NotifyChanged(Reason);
}

void USharedGameSettingValueBool::LoadFromPreferences()
{
	if (!bIsUserPreference)
	{
		return;
	}

	if (USharedUserPreferencesSubsystem* Preferences = GetPreferences();
		Preferences && Preferences->HasKey(GetPreferenceKey()))
	{
		SetValue(Preferences->GetBool(GetPreferenceKey(), GetDefaultValue()));
		NotifyChanged(ESharedGameSettingChangeReason::Loaded);
	}
}
