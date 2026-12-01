// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSettingValueColor.h"

#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueColor)

namespace SharedGameSettingValueColorPrivate
{
	/** Stored as sRGB hex so the preferences file stays readable and hand-editable. */
	FString ToHexString(const FLinearColor& Color)
	{
		return TEXT("#") + Color.ToFColor(true).ToHex();
	}

	/**
	 * Accepts only "#RRGGBB" or "#RRGGBBAA". FColor::FromHex silently turns malformed input into
	 * transparent black, so a hand-edited typo must be rejected here instead.
	 */
	bool TryParseHexString(const FString& HexString, FLinearColor& OutColor)
	{
		const FString Digits = HexString.StartsWith(TEXT("#")) ? HexString.RightChop(1) : HexString;
		if (Digits.Len() != 6 && Digits.Len() != 8)
		{
			return false;
		}

		for (const TCHAR Character : Digits)
		{
			if (!FChar::IsHexDigit(Character))
			{
				return false;
			}
		}

		OutColor = FLinearColor(FColor::FromHex(Digits));
		return true;
	}
}

void USharedGameSettingValueColor::EditValue(FLinearColor Value, bool bIsReset)
{
	Value = Value.GetClamped();
	if (!bAllowAlpha)
	{
		Value.A = 1.0f;
	}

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

void USharedGameSettingValueColor::ApplyPendingChange()
{
	if (PendingValue.IsSet())
	{
		const FLinearColor Value = PendingValue.GetValue();
		PendingValue.Reset();
		CommitValue(Value, ESharedGameSettingChangeReason::Applied);
	}
}

void USharedGameSettingValueColor::RevertPendingChange()
{
	if (PendingValue.IsSet())
	{
		PendingValue.Reset();
		NotifyChanged(ESharedGameSettingChangeReason::Reverted);
	}
}

void USharedGameSettingValueColor::CommitValue(const FLinearColor& Value, ESharedGameSettingChangeReason Reason)
{
	SetValue(Value);

	if (bIsUserPreference)
	{
		if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
		{
			Preferences->SetString(GetPreferenceKey(), SharedGameSettingValueColorPrivate::ToHexString(Value));
		}
	}

	NotifyChanged(Reason);
}

void USharedGameSettingValueColor::LoadFromPreferences()
{
	if (!bIsUserPreference)
	{
		return;
	}

	USharedUserPreferencesSubsystem* Preferences = GetPreferences();
	if (!Preferences || !Preferences->HasKey(GetPreferenceKey()))
	{
		return;
	}

	FLinearColor StoredColor;
	if (SharedGameSettingValueColorPrivate::TryParseHexString(Preferences->GetString(GetPreferenceKey()), StoredColor))
	{
		if (!bAllowAlpha)
		{
			StoredColor.A = 1.0f;
		}

		SetValue(StoredColor);
		NotifyChanged(ESharedGameSettingChangeReason::Loaded);
	}
}
