// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_DisplayScreen.h"

#include "GenericPlatform/GenericApplication.h"
#include "Utils/SharedResolutionUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_DisplayScreen)

#define LOCTEXT_NAMESPACE "SharedSettings"

namespace SharedSettingsDisplayScreen
{
	static FText GetDisplayName(const FMonitorInfo& Monitor)
	{
		FString MonitorName = Monitor.FriendlyName;
		if (MonitorName.IsEmpty())
		{
			MonitorName = Monitor.Name;
		}

		if (MonitorName.IsEmpty())
		{
			MonitorName = LOCTEXT("UnnamedDisplay", "Display").ToString();
		}

		return FText::FromString(MonitorName);
	}
}

int32 USharedGameSettingValueDiscrete_DisplayScreen::GetSelectedIndex_Implementation() const
{
	const int32 MonitorIndex = SharedGameSettingsUtils::GetCurrentMonitorIndex();
	return MonitorIndex != INDEX_NONE ? MonitorIndex : 0;
}

TArray<FText> USharedGameSettingValueDiscrete_DisplayScreen::GetOptions_Implementation() const
{
	const FDisplayMetrics DisplayMetrics = SharedGameSettingsUtils::GetDisplayMetrics();

	TArray<FText> Options;
	Options.Reserve(DisplayMetrics.MonitorInfo.Num());

	for (int32 Index = 0; Index < DisplayMetrics.MonitorInfo.Num(); ++Index)
	{
		Options.Add(SharedSettingsDisplayScreen::GetDisplayName(DisplayMetrics.MonitorInfo[Index]));
	}

	return Options;
}

int32 USharedGameSettingValueDiscrete_DisplayScreen::GetDefaultIndex_Implementation() const
{
	// The primary monitor.
	const FDisplayMetrics DisplayMetrics = SharedGameSettingsUtils::GetDisplayMetrics();
	const int32 PrimaryIndex = DisplayMetrics.MonitorInfo.IndexOfByPredicate([](const FMonitorInfo& Monitor) { return Monitor.bIsPrimary; });
	return PrimaryIndex != INDEX_NONE ? PrimaryIndex : 0;
}

#undef LOCTEXT_NAMESPACE
