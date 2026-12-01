// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"

#include "Storage/SharedUserPreferencesSubsystem.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_WindowMode)

#define LOCTEXT_NAMESPACE "SharedSettings"

namespace SharedSettingsWindowMode
{
	// Option order is Fullscreen, Borderless, Windowed - kept in sync with GetOptions(). These are the choices;
	// Fullscreen is applied as WindowedFullscreen.
	static const EWindowMode::Type Modes[] =
	{
		EWindowMode::Fullscreen,
		EWindowMode::WindowedFullscreen,
		EWindowMode::Windowed
	};
	static constexpr int32 NumModes = UE_ARRAY_COUNT(Modes);
}

EWindowMode::Type USharedGameSettingValueDiscrete_WindowMode::GetDisplayWindowMode() const
{
	return SharedSettingsWindowMode::Modes[FMath::Clamp(GetDisplayIndex(), 0, SharedSettingsWindowMode::NumModes - 1)];
}

void USharedGameSettingValueDiscrete_WindowMode::SetAppliedWindowMode(const EWindowMode::Type WindowMode)
{
	if (WindowMode == EWindowMode::Windowed)
	{
		return;
	}

	// Saved even when this isn't a user preference: UGameUserSettings stores both choices as WindowedFullscreen.
	bIsFullscreenApplied = WindowMode == EWindowMode::Fullscreen;
	if (USharedUserPreferencesSubsystem* Preferences = GetPreferences())
	{
		Preferences->SetNumber(GetPreferenceKey(), bIsFullscreenApplied ? 0.0f : 1.0f);
	}
}

void USharedGameSettingValueDiscrete_WindowMode::ConfirmAppliedWindowMode()
{
	bIsFullscreenConfirmed = bIsFullscreenApplied;
}

void USharedGameSettingValueDiscrete_WindowMode::RevertAppliedWindowMode()
{
	SetAppliedWindowMode(bIsFullscreenConfirmed ? EWindowMode::Fullscreen : EWindowMode::WindowedFullscreen);
}

int32 USharedGameSettingValueDiscrete_WindowMode::GetSelectedIndex_Implementation() const
{
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return DefaultIndex;
	}

	if (Settings->GetFullscreenMode() == EWindowMode::Windowed)
	{
		return 2;
	}

	return bIsFullscreenApplied ? 0 : 1;
}

void USharedGameSettingValueDiscrete_WindowMode::LoadFromPreferences()
{
	// Only restores the choice; UGameUserSettings already applied the window mode at startup.
	const USharedUserPreferencesSubsystem* Preferences = GetPreferences();
	const bool bHasSavedChoice = Preferences && Preferences->HasKey(GetPreferenceKey());
	bIsFullscreenApplied = (bHasSavedChoice ? FMath::RoundToInt(Preferences->GetNumber(GetPreferenceKey())) : DefaultIndex) == 0;

	// Exclusive fullscreen saved by an earlier version becomes the Fullscreen choice.
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings(); Settings && Settings->GetFullscreenMode() == EWindowMode::Fullscreen)
	{
		bIsFullscreenApplied = true;
		Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
		Settings->ApplyResolutionSettings(false);
	}
	ConfirmAppliedWindowMode();
}

TArray<FText> USharedGameSettingValueDiscrete_WindowMode::GetOptions_Implementation() const
{
	return {
		LOCTEXT("WindowModeFullscreen", "Fullscreen"),
		LOCTEXT("WindowModeBorderless", "Borderless"),
		LOCTEXT("WindowModeWindowed", "Windowed")
	};
}

int32 USharedGameSettingValueDiscrete_WindowMode::GetDefaultIndex_Implementation() const
{
	return DefaultIndex;
}

#undef LOCTEXT_NAMESPACE
