// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSettingValueDiscrete.h"

#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete)

void USharedGameSettingValueDiscrete::EditIndex(int32 Index, bool bIsReset)
{
	if (bRequiresApply)
	{
		PendingIndex = Index;
		NotifyChanged(bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Edited);
	}
	else
	{
		CommitIndex(Index, bIsReset ? ESharedGameSettingChangeReason::Reset : ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueDiscrete::ApplyPendingChange()
{
	if (PendingIndex.IsSet())
	{
		const int32 Index = PendingIndex.GetValue();
		PendingIndex.Reset();
		CommitIndex(Index, ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueDiscrete::RevertPendingChange()
{
	if (PendingIndex.IsSet())
	{
		PendingIndex.Reset();
		NotifyChanged(ESharedGameSettingChangeReason::Reverted);
	}
}

void USharedGameSettingValueDiscrete::CommitIndex(int32 Index, ESharedGameSettingChangeReason Reason)
{
	SetSelectedIndex(Index);

	if (bIsUserPreference)
	{
		if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
		{
			Preferences->SetNumber(GetPreferenceKey(), static_cast<float>(Index));
		}
	}

	NotifyChanged(Reason);
}

void USharedGameSettingValueDiscrete::LoadFromPreferences()
{
	if (!bIsUserPreference)
	{
		return;
	}

	if (USharedUserPreferencesSubsystem* Preferences = GetPreferences();
		Preferences && Preferences->HasKey(GetPreferenceKey()))
	{
		SetSelectedIndex(FMath::RoundToInt(Preferences->GetNumber(GetPreferenceKey(), static_cast<float>(GetDefaultIndex()))));
		NotifyChanged(ESharedGameSettingChangeReason::Loaded);
	}
}
