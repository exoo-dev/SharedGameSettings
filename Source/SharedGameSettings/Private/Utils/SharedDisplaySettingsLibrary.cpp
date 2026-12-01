// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Utils/SharedDisplaySettingsLibrary.h"

#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"
#include "Core/SharedGameSettingRegistry.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedDisplaySettingsLibrary)

namespace SharedDisplaySettingsLibraryPrivate
{
	static USharedGameSettingValueDiscrete_WindowMode* GetWindowModeSetting()
	{
		const UGameInstance* GameInstance = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetGameInstance() : nullptr;
		const ULocalPlayer* LocalPlayer = GameInstance ? GameInstance->GetFirstGamePlayer() : nullptr;
		const USharedGameSettingRegistry* Registry = LocalPlayer ? LocalPlayer->GetSubsystem<USharedGameSettingRegistry>() : nullptr;
		return Registry ? Registry->FindSetting<USharedGameSettingValueDiscrete_WindowMode>() : nullptr;
	}
}

void USharedDisplaySettingsLibrary::ConfirmDisplaySettings()
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		if (USharedGameSettingValueDiscrete_WindowMode* WindowMode = SharedDisplaySettingsLibraryPrivate::GetWindowModeSetting())
		{
			WindowMode->ConfirmAppliedWindowMode();
		}
		Settings->ConfirmVideoMode();
		Settings->SaveSettings();
	}
}

void USharedDisplaySettingsLibrary::RevertDisplaySettings()
{
	UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return;
	}

	if (USharedGameSettingValueDiscrete_WindowMode* WindowMode = SharedDisplaySettingsLibraryPrivate::GetWindowModeSetting())
	{
		WindowMode->RevertAppliedWindowMode();
	}

	// RevertVideoMode only restores the stored values; the window needs its own apply. Settings rows refresh from the
	// engine's video-revert event.
	Settings->RevertVideoMode();
	Settings->ApplyResolutionSettings(false);
	Settings->SaveSettings();
}
