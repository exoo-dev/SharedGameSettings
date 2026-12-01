// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_AspectRatio.h"

#include "BuiltIn/SharedGameSettingValueDiscrete_DisplayScreen.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_AspectRatio)

#define LOCTEXT_NAMESPACE "SharedSettings"

ESharedAspectRatio USharedGameSettingValueDiscrete_AspectRatio::GetDisplayAspectRatio() const
{
	const TArray<ESharedAspectRatio> AspectRatios = SharedGameSettingsUtils::GetAllowedAspectRatios();
	const int32 Index = GetDisplayIndex();
	return AspectRatios.IsValidIndex(Index) ? AspectRatios[Index] : GetCurrentAspectRatio();
}

int32 USharedGameSettingValueDiscrete_AspectRatio::GetSelectedIndex_Implementation() const
{
	return FMath::Max(0, SharedGameSettingsUtils::GetAllowedAspectRatios().Find(GetCurrentAspectRatio()));
}

TArray<FText> USharedGameSettingValueDiscrete_AspectRatio::GetOptions_Implementation() const
{
	TArray<FText> Options;
	for (const ESharedAspectRatio AspectRatio : SharedGameSettingsUtils::GetAllowedAspectRatios())
	{
		Options.Add(UEnum::GetDisplayValueAsText(AspectRatio));
	}

	return Options;
}

int32 USharedGameSettingValueDiscrete_AspectRatio::GetDefaultIndex_Implementation() const
{
	const FIntPoint MonitorResolution = SharedGameSettingsUtils::GetMonitorResolution(GetDisplayedMonitorIndex());
	return FMath::Max(0, SharedGameSettingsUtils::GetAllowedAspectRatios().Find(SharedGameSettingsUtils::GetNearestAllowedAspectRatio(MonitorResolution)));
}

bool USharedGameSettingValueDiscrete_AspectRatio::IsEditable_Implementation(FText& OutDisabledReason) const
{
	const EWindowMode::Type WindowMode = GetDisplayedWindowMode();
	if (WindowMode == EWindowMode::WindowedFullscreen)
	{
		OutDisabledReason = LOCTEXT("AspectRatioBorderless", "Borderless uses the monitor's aspect ratio.");
		return false;
	}

	if (WindowMode == EWindowMode::Windowed)
	{
		OutDisabledReason = LOCTEXT("AspectRatioWindowed", "Windowed uses the window's aspect ratio.");
		return false;
	}

	return true;
}

bool USharedGameSettingValueDiscrete_AspectRatio::DependsOn(const USharedGameSettingValueDiscrete_Display* Setting) const
{
	return Setting->IsA<USharedGameSettingValueDiscrete_DisplayScreen>() || Setting->IsA<USharedGameSettingValueDiscrete_WindowMode>();
}

ESharedAspectRatio USharedGameSettingValueDiscrete_AspectRatio::GetCurrentAspectRatio() const
{
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings || FollowsMonitor())
	{
		return SharedGameSettingsUtils::GetNearestAllowedAspectRatio(SharedGameSettingsUtils::GetMonitorResolution(GetDisplayedMonitorIndex()));
	}

	return SharedGameSettingsUtils::GetNearestAllowedAspectRatio(Settings->GetScreenResolution());
}

#undef LOCTEXT_NAMESPACE
