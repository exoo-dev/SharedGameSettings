// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Utils/SharedResolutionUtils.h"
#include "SharedGameSettingsDeveloperSettings.generated.h"

class USharedGameSettingCollection;

/** When the user-preferences store writes to disk. */
UENUM()
enum class ESharedPreferencesFlushMode : uint8
{
	/** Writes are coalesced and saved shortly after the last change. */
	Deferred,
	/** Every change is written immediately. */
	Immediate
};

/** Where the user-preferences document is stored. Override per platform in <Platform>Game.ini. */
UENUM()
enum class ESharedPreferencesStorageLocation : uint8
{
	/** Per-OS-user settings directory (e.g. %LOCALAPPDATA%/<Project>). Always writable. */
	UserSettings UMETA(DisplayName = "User Settings Directory"),

	/** The project Saved dir: <Project>/Saved, or %LOCALAPPDATA%/<Project>/Saved in Shipping desktop builds. */
	ProjectSaved UMETA(DisplayName = "Project Saved Directory"),

	/** The platform's save system, tied to the signed-in user. Use on consoles. */
	PlatformSave UMETA(DisplayName = "Platform Save System")
};

/**
 * Project settings for the Shared Settings system (Project Settings > Plugins > Shared Settings).
 *
 * Only the collections listed here are registered, in array order, which is also their apply
 * order. Explicit opt-in keeps bundled example collections inert until a project adds them, and
 * gives dependent settings a deterministic application sequence.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Shared Game Settings"))
class SHAREDGAMESETTINGS_API USharedGameSettingsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Groups this under the "Plugins" section of Project Settings. */
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** Setting collections to register, in apply order. */
	UPROPERTY(EditAnywhere, Config, Category = "Shared Game Settings")
	TArray<TSoftObjectPtr<USharedGameSettingCollection>> SettingCollections;

	/** Aspect ratios the Aspect Ratio setting offers, in this order; Resolution lists only sizes matching them. */
	UPROPERTY(EditAnywhere, Config, Category = "Display")
	TArray<ESharedAspectRatio> AllowedAspectRatios = { ESharedAspectRatio::Ratio_16_9, ESharedAspectRatio::Ratio_16_10, ESharedAspectRatio::Ratio_4_3, ESharedAspectRatio::Ratio_21_9 };

	/**
	 * Caps the gameplay view at the widest allowed aspect ratio, with bars on wider screens, so no player sees more.
	 * Needs USharedGameViewportClient, or a viewport client calling SharedGameSettingsUtils::ApplyGameplayAspectRatioCap.
	 */
	UPROPERTY(EditAnywhere, Config, Category = "Display")
	bool bLimitGameplayAspectRatio = false;

	/** Whether preference changes are written immediately or coalesced into a deferred save. */
	UPROPERTY(EditAnywhere, Config, Category = "User Preferences")
	ESharedPreferencesFlushMode PreferencesFlushMode = ESharedPreferencesFlushMode::Deferred;

	/** Base directory the preferences file is stored under. */
	UPROPERTY(EditAnywhere, Config, Category = "User Preferences")
	ESharedPreferencesStorageLocation PreferencesStorageLocation = ESharedPreferencesStorageLocation::UserSettings;

	/** File name / relative path (under the base directory) of the preferences file. */
	UPROPERTY(EditAnywhere, Config, Category = "User Preferences",
		meta = (EditCondition = "PreferencesStorageLocation != ESharedPreferencesStorageLocation::PlatformSave", EditConditionHides))
	FString PreferencesRelativeFilePath = TEXT("UserPreferences.json");

	/** Save slot name used with the platform save system. */
	UPROPERTY(EditAnywhere, Config, Category = "User Preferences", meta = (EditCondition = "PreferencesStorageLocation == ESharedPreferencesStorageLocation::PlatformSave", EditConditionHides))
	FString PreferencesSaveSlotName = TEXT("UserPreferences");
};
