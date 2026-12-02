// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSettingRegistry.h"

#include "Core/SharedGameSetting.h"
#include "Core/SharedGameSettingCollection.h"
#include "Core/SharedGameSettingsDeveloperSettings.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameUserSettings.h"
#include "SharedGameSettingsLog.h"
#include "Storage/SharedUserPreferencesSubsystem.h"
#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingRegistry)

void USharedGameSettingRegistry::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Settings restore their saved values below, so the preferences store must exist first.
	Collection.InitializeDependency<USharedUserPreferencesSubsystem>();

	RegisterConfiguredCollections();

	// Restore persisted user-preference values now that every setting is registered.
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->LoadFromPreferences();
		}
	}

	if (UGameUserSettings* GameUserSettings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		BoundGameUserSettings = GameUserSettings;
		VideoModeRevertedHandle = GameUserSettings
		->OnGameUserSettingsVideoRevert.AddUObject(this, &ThisClass::HandleGameUserSettingsVideoReverted);
	}
}

void USharedGameSettingRegistry::Deinitialize()
{
	if (UGameUserSettings* GameUserSettings = BoundGameUserSettings.Get(); IsValid(GameUserSettings) && VideoModeRevertedHandle.IsValid())
	{
		GameUserSettings->OnGameUserSettingsVideoRevert.Remove(VideoModeRevertedHandle);
	}
	VideoModeRevertedHandle.Reset();
	BoundGameUserSettings.Reset();

	RegisteredSettings.Reset();
	Super::Deinitialize();
}

void USharedGameSettingRegistry::RegisterConfiguredCollections()
{
	const USharedGameSettingsDeveloperSettings* Settings = GetDefault<USharedGameSettingsDeveloperSettings>();
	if (!Settings)
	{
		return;
	}

	// Array order is intentional: it is also the apply order for dependent settings.
	for (const TSoftObjectPtr<USharedGameSettingCollection>& SoftCollection : Settings->SettingCollections)
	{
		if (const USharedGameSettingCollection* SettingCollection = SoftCollection.LoadSynchronous())
		{
			RegisterCollection(SettingCollection);
		}
	}
}

void USharedGameSettingRegistry::RegisterCollection(const USharedGameSettingCollection* Collection)
{
	if (!IsValid(Collection))
	{
		return;
	}

	ULocalPlayer* OwningPlayer = GetLocalPlayer<ULocalPlayer>();

	for (const TObjectPtr<USharedGameSetting>& Template : Collection->Settings)
	{
		if (!Template)
		{
			continue;
		}

		if (Template->SettingID.IsNone())
		{
			UE_LOG(LogSharedGameSettings, Warning, TEXT("Setting registry skipped a setting with no SettingID in collection '%s'."), *GetNameSafe(Collection));
			continue;
		}

		if (RegisteredSettings.Contains(Template->SettingID))
		{
			UE_LOG(LogSharedGameSettings, Warning, TEXT("Setting registry skipped duplicate SettingID '%s' in collection '%s'; the first one is kept."), *Template->SettingID.ToString(), *GetNameSafe(Collection));
			continue;
		}

		// Duplicate so each local player owns mutable state independent of the shared asset.
		USharedGameSetting* Instance = DuplicateObject<USharedGameSetting>(Template, this);
		Instance->Initialize(OwningPlayer);
		Instance->OnSettingChanged.AddDynamic(this, &USharedGameSettingRegistry::HandleSettingChanged);
		RegisteredSettings.Add(Instance->SettingID, Instance);
	}
}

void USharedGameSettingRegistry::HandleSettingChanged(USharedGameSetting* ChangedSetting, ESharedGameSettingChangeReason Reason)
{
	OnAnySettingChanged.Broadcast(ChangedSetting, Reason);
}

void USharedGameSettingRegistry::HandleGameUserSettingsVideoReverted()
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->NotifyChanged(ESharedGameSettingChangeReason::External);
		}
	}
}

USharedGameSetting* USharedGameSettingRegistry::FindSettingByID(FName SettingID) const
{
	const TObjectPtr<USharedGameSetting>* Found = RegisteredSettings.Find(SettingID);
	return Found ? *Found : nullptr;
}

USharedGameSetting* USharedGameSettingRegistry::FindSettingByClass(const TSubclassOf<USharedGameSetting> SettingClass) const
{
	if (!SettingClass)
	{
		return nullptr;
	}

	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value) && Pair.Value->IsA(SettingClass))
		{
			return Pair.Value;
		}
	}
	return nullptr;
}

TArray<USharedGameSetting*> USharedGameSettingRegistry::GetSettingsInCategory(FName Category) const
{
	// Map iteration follows registration order because settings are never removed.
	TArray<USharedGameSetting*> CategorySettings;
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (USharedGameSetting* Setting = Pair.Value; IsValid(Setting) && Setting->SettingCategory == Category)
		{
			CategorySettings.Add(Setting);
		}
	}
	return CategorySettings;
}

void USharedGameSettingRegistry::ApplyAllSettings()
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->ApplySetting();
		}
	}
}

void USharedGameSettingRegistry::ResetAllSettings()
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->ResetToDefault();
		}
	}
}

bool USharedGameSettingRegistry::HasPendingChanges() const
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value) && Pair.Value->HasPendingChange())
		{
			return true;
		}
	}
	return false;
}

void USharedGameSettingRegistry::ApplyPendingChanges()
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->ApplyPendingChange();
		}
	}
}

void USharedGameSettingRegistry::RevertPendingChanges()
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->RevertPendingChange();
		}
	}
}

bool USharedGameSettingRegistry::HasPendingChangesInCategory(FName Category) const
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (USharedGameSetting* Setting = Pair.Value;
			IsValid(Setting) && Setting->SettingCategory == Category && Setting->HasPendingChange())
		{
			return true;
		}
	}
	return false;
}

void USharedGameSettingRegistry::ApplyPendingChangesInCategory(FName Category)
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (USharedGameSetting* Setting = Pair.Value;
			IsValid(Setting) && Setting->SettingCategory == Category)
		{
			Setting->ApplyPendingChange();
		}
	}
}

void USharedGameSettingRegistry::RevertPendingChangesInCategory(FName Category)
{
	for (const TPair<FName, TObjectPtr<USharedGameSetting>>& Pair : RegisteredSettings)
	{
		if (USharedGameSetting* Setting = Pair.Value;
			IsValid(Setting) && Setting->SettingCategory == Category)
		{
			Setting->RevertPendingChange();
		}
	}
}
