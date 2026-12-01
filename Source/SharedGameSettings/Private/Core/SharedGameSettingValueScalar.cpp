// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSettingValueScalar.h"

#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueScalar)

void USharedGameSettingValueScalar::EditValue(float Value, bool bIsReset)
{
	Value = FMath::Clamp(Value, MinValue, MaxValue);

	if (bRequiresApply)
	{
		PendingValue = Value;
		NotifyChanged(bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Edited);
	}
	else
	{
		CommitValue(Value, bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueScalar::ApplyPendingChange()
{
	if (PendingValue.IsSet())
	{
		const float Value = PendingValue.GetValue();
		PendingValue.Reset();
		CommitValue(Value, ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueScalar::RevertPendingChange()
{
	if (PendingValue.IsSet())
	{
		PendingValue.Reset();
		NotifyChanged(ESharedGameSettingChangeReason::Reverted);
	}
}

void USharedGameSettingValueScalar::CommitValue(float Value, ESharedGameSettingChangeReason Reason)
{
	SetValue(Value);

	if (bIsUserPreference)
	{
		if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
		{
			Preferences->SetNumber(GetPreferenceKey(), Value);
		}
	}

	NotifyChanged(Reason);
}

void USharedGameSettingValueScalar::LoadFromPreferences()
{
	if (!bIsUserPreference)
	{
		return;
	}

	if (USharedUserPreferencesSubsystem* Preferences = GetPreferences();
		Preferences && Preferences->HasKey(GetPreferenceKey()))
	{
		SetValue(FMath::Clamp(Preferences->GetNumber(GetPreferenceKey(), GetDefaultValue()), MinValue, MaxValue));
		NotifyChanged(ESharedGameSettingChangeReason::Loaded);
	}
}
