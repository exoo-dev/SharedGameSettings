// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_Resolution.h"

#include "BuiltIn/SharedGameSettingValueDiscrete_AspectRatio.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_DisplayScreen.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_Resolution)

#define LOCTEXT_NAMESPACE "SharedSettings"

FIntPoint USharedGameSettingValueDiscrete_Resolution::GetDisplayResolution() const
{
	const TArray<FIntPoint> Resolutions = GetResolutionOptions();
	const int32 Index = GetDisplayIndex();
	return Resolutions.IsValidIndex(Index) ? Resolutions[Index] : FIntPoint::ZeroValue;
}

int32 USharedGameSettingValueDiscrete_Resolution::GetSelectedIndex_Implementation() const
{
	const TArray<FIntPoint> Resolutions = GetResolutionOptions();

	// Start at the monitor's own resolution when the monitor decides, or the highest one if it isn't listed.
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings || FollowsMonitor())
	{
		const int32 MonitorResolutionIndex = Resolutions.Find(SharedGameSettingsUtils::GetMonitorResolution(GetDisplayedMonitorIndex()));
		return MonitorResolutionIndex != INDEX_NONE ? MonitorResolutionIndex : FMath::Max(0, Resolutions.Num() - 1);
	}

	// Otherwise keep the current resolution, or the closest one when the options don't include it.
	const FIntPoint CurrentResolution = Settings->GetScreenResolution();
	int32 ClosestIndex = Resolutions.Num() - 1;
	int64 ClosestDistance = MAX_int64;
	for (int32 Index = 0; Index < Resolutions.Num(); ++Index)
	{
		const int64 DeltaX = Resolutions[Index].X - CurrentResolution.X;
		const int64 DeltaY = Resolutions[Index].Y - CurrentResolution.Y;
		const int64 Distance = DeltaX * DeltaX + DeltaY * DeltaY;
		if (Distance < ClosestDistance)
		{
			ClosestIndex = Index;
			ClosestDistance = Distance;
		}
	}

	return FMath::Max(0, ClosestIndex);
}

TArray<FText> USharedGameSettingValueDiscrete_Resolution::GetOptions_Implementation() const
{
	TArray<FText> Labels;
	for (const FIntPoint& Resolution : GetResolutionOptions())
	{
		Labels.Add(SharedGameSettingsUtils::FormatResolution(Resolution));
	}

	return Labels;
}

int32 USharedGameSettingValueDiscrete_Resolution::GetDefaultIndex_Implementation() const
{
	// The highest resolution available.
	return FMath::Max(0, GetResolutionOptions().Num() - 1);
}

bool USharedGameSettingValueDiscrete_Resolution::IsEditable_Implementation(FText& OutDisabledReason) const
{
	const EWindowMode::Type WindowMode = GetDisplayedWindowMode();
	if (WindowMode == EWindowMode::WindowedFullscreen)
	{
		OutDisabledReason = LOCTEXT("ResolutionBorderless", "Borderless uses the monitor's resolution.");
		return false;
	}

	if (WindowMode == EWindowMode::Windowed)
	{
		OutDisabledReason = LOCTEXT("ResolutionWindowed", "Windowed uses the window's size.");
		return false;
	}

	return true;
}

bool USharedGameSettingValueDiscrete_Resolution::DependsOn(const USharedGameSettingValueDiscrete_Display* Setting) const
{
	return Setting->IsA<USharedGameSettingValueDiscrete_DisplayScreen>()
		|| Setting->IsA<USharedGameSettingValueDiscrete_WindowMode>()
		|| Setting->IsA<USharedGameSettingValueDiscrete_AspectRatio>();
}

TArray<FIntPoint> USharedGameSettingValueDiscrete_Resolution::GetResolutionOptions() const
{
	return SharedGameSettingsUtils::GetResolutionsForWindowMode(GetDisplayedWindowMode(), GetDisplayedMonitorIndex(), GetDisplayedAspectRatio());
}

#undef LOCTEXT_NAMESPACE
