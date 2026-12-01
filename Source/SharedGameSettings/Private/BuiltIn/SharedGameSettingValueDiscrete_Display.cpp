// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_Display.h"

#include "BuiltIn/SharedGameSettingValueDiscrete_AspectRatio.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_DisplayScreen.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_Resolution.h"
#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"
#include "Core/SharedGameSettingRegistry.h"
#include "GenericPlatform/GenericApplication.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_Display)

namespace SharedDisplaySettingsPrivate
{
	template <typename SettingType>
	static SettingType* FindDisplaySetting(const USharedGameSetting* Context)
	{
		const USharedGameSettingRegistry* Registry = Context->GetTypedOuter<USharedGameSettingRegistry>();
		return Registry ? Registry->FindSetting<SettingType>() : nullptr;
	}
}

void USharedGameSettingValueDiscrete_Display::OnInitialized()
{
	Super::OnInitialized();

	if (USharedGameSettingRegistry* Registry = GetTypedOuter<USharedGameSettingRegistry>())
	{
		Registry->OnAnySettingChanged.AddDynamic(this, &ThisClass::HandleAnySettingChanged);
	}
}

void USharedGameSettingValueDiscrete_Display::SetSelectedIndex_Implementation(const int32 Index)
{
	// The display values only work together, so every write applies the whole group.
	PendingIndex = Index;
	RequestDisplayApply();
}

void USharedGameSettingValueDiscrete_Display::ApplySetting_Implementation()
{
	// The registry calls this for each display setting; the engine ignores a request matching the current mode.
	RequestDisplayApply();
}

int32 USharedGameSettingValueDiscrete_Display::GetDisplayedMonitorIndex() const
{
	const USharedGameSettingValueDiscrete_DisplayScreen* DisplayScreen = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_DisplayScreen>(this);
	return DisplayScreen ? DisplayScreen->GetDisplayIndex() : SharedGameSettingsUtils::GetCurrentMonitorIndex();
}

EWindowMode::Type USharedGameSettingValueDiscrete_Display::GetDisplayedWindowMode() const
{
	if (const USharedGameSettingValueDiscrete_WindowMode* WindowMode = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_WindowMode>(this))
	{
		return WindowMode->GetDisplayWindowMode();
	}

	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	return Settings ? Settings->GetFullscreenMode() : EWindowMode::WindowedFullscreen;
}

TOptional<ESharedAspectRatio> USharedGameSettingValueDiscrete_Display::GetDisplayedAspectRatio() const
{
	if (const USharedGameSettingValueDiscrete_AspectRatio* AspectRatio = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_AspectRatio>(this))
	{
		return AspectRatio->GetDisplayAspectRatio();
	}

	return {};
}

FIntPoint USharedGameSettingValueDiscrete_Display::GetDisplayedResolution() const
{
	if (const USharedGameSettingValueDiscrete_Resolution* Resolution = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_Resolution>(this))
	{
		return Resolution->GetDisplayResolution();
	}

	if (GetDisplayedWindowMode() == EWindowMode::WindowedFullscreen)
	{
		return SharedGameSettingsUtils::GetMonitorResolution(GetDisplayedMonitorIndex());
	}

	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	return Settings ? Settings->GetScreenResolution() : FIntPoint::ZeroValue;
}

bool USharedGameSettingValueDiscrete_Display::IsMonitorChangeStaged() const
{
	const USharedGameSettingValueDiscrete_DisplayScreen* DisplayScreen = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_DisplayScreen>(this);
	return DisplayScreen && DisplayScreen->HasPendingChange() && DisplayScreen->GetDisplayIndex() != DisplayScreen->GetSelectedIndex();
}

bool USharedGameSettingValueDiscrete_Display::FollowsMonitor() const
{
	if (GetDisplayedWindowMode() == EWindowMode::WindowedFullscreen || IsMonitorChangeStaged())
	{
		return true;
	}

	// Entering Fullscreen starts at the monitor's own resolution, not at the previous window's size.
	const USharedGameSettingValueDiscrete_WindowMode* WindowMode = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_WindowMode>(this);
	return WindowMode && WindowMode->GetDisplayWindowMode() == EWindowMode::Fullscreen && WindowMode->GetSelectedIndex() != WindowMode->GetDisplayIndex();
}

void USharedGameSettingValueDiscrete_Display::RequestDisplayApply()
{
	// Capture the whole group before clearing staged picks.
	const int32 MonitorIndex = GetDisplayedMonitorIndex();
	const EWindowMode::Type WindowMode = GetDisplayedWindowMode();
	const FIntPoint Resolution = GetDisplayedResolution();
	for (USharedGameSettingValueDiscrete_Display* Setting : GetDisplaySettings())
	{
		Setting->PendingIndex.Reset();
	}

	if (USharedGameSettingValueDiscrete_WindowMode* WindowModeSetting = SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_WindowMode>(this))
	{
		WindowModeSetting->SetAppliedWindowMode(WindowMode);
	}

	UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (Settings && Resolution.X > 0 && Resolution.Y > 0)
	{
		const FDisplayMetrics Metrics = SharedGameSettingsUtils::GetDisplayMetrics();
		if (Metrics.MonitorInfo.IsValidIndex(MonitorIndex))
		{
			Settings->SetDisplayProperties(Metrics.MonitorInfo[MonitorIndex].ID, MonitorIndex);
		}

		// Fullscreen is presented borderless too; it only keeps the resolution and aspect ratio editable.
		Settings->SetFullscreenMode(WindowMode == EWindowMode::Windowed ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen);
		Settings->SetScreenResolution(Resolution);
		Settings->ApplyResolutionSettings(false);
	}

	NotifyDisplaySettings(ESharedGameSettingChangeReason::Applied);
}

TArray<USharedGameSettingValueDiscrete_Display*, TInlineAllocator<4>> USharedGameSettingValueDiscrete_Display::GetDisplaySettings()
{
	TArray<USharedGameSettingValueDiscrete_Display*, TInlineAllocator<4>> DisplaySettings;
	DisplaySettings.Add(this);
	DisplaySettings.AddUnique(SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_DisplayScreen>(this));
	DisplaySettings.AddUnique(SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_WindowMode>(this));
	DisplaySettings.AddUnique(SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_AspectRatio>(this));
	DisplaySettings.AddUnique(SharedDisplaySettingsPrivate::FindDisplaySetting<USharedGameSettingValueDiscrete_Resolution>(this));
	DisplaySettings.Remove(nullptr);
	return DisplaySettings;
}

void USharedGameSettingValueDiscrete_Display::NotifyDisplaySettings(const ESharedGameSettingChangeReason Reason)
{
	for (USharedGameSettingValueDiscrete_Display* DisplaySetting : GetDisplaySettings())
	{
		DisplaySetting->NotifyChanged(Reason);
	}
}

void USharedGameSettingValueDiscrete_Display::HandleAnySettingChanged(USharedGameSetting* ChangedSetting, const ESharedGameSettingChangeReason Reason)
{
	if (Reason != ESharedGameSettingChangeReason::Edited && Reason != ESharedGameSettingChangeReason::Reset && Reason != ESharedGameSettingChangeReason::Reverted)
	{
		return;
	}

	// A staged pick indexes options built from the other display values, so it is stale once they change.
	const USharedGameSettingValueDiscrete_Display* ChangedDisplaySetting = Cast<USharedGameSettingValueDiscrete_Display>(ChangedSetting);
	if (ChangedDisplaySetting && ChangedDisplaySetting != this && HasPendingChange() && DependsOn(ChangedDisplaySetting))
	{
		RevertPendingChange();
	}
}
