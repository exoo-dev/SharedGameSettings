// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "SharedGameSettingRegistry.generated.h"

class USharedGameSettingCollection;
class UGameUserSettings;

/** Broadcast whenever any registered setting changes, with the reason; drives row refreshes and edit conditions. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSharedAnyGameSettingChanged, USharedGameSetting*, ChangedSetting, ESharedGameSettingChangeReason, Reason);

/**
 * Per-local-player registry of settings.
 *
 * On initialization it registers a per-player copy of each setting in the configured collections.
 * UI looks settings up by SettingID and drives apply/reset through here; grouping into pages is a
 * UI concern. Being local-player-scoped, it is never created on a dedicated server (no local
 * players there).
 */
UCLASS()
class SHAREDGAMESETTINGS_API USharedGameSettingRegistry : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem

	/** Finds a registered setting by its SettingID, or nullptr. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	USharedGameSetting* FindSettingByID(FName SettingID) const;

	/** Finds the first registered setting of this class or a subclass, or nullptr. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting", meta = (DeterminesOutputType = "SettingClass"))
	USharedGameSetting* FindSettingByClass(TSubclassOf<USharedGameSetting> SettingClass) const;

	template <typename SettingType>
	SettingType* FindSetting() const
	{
		return Cast<SettingType>(FindSettingByClass(SettingType::StaticClass()));
	}

	/** Returns the registered settings in Category, in collection order, e.g. to build one menu tab. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	TArray<USharedGameSetting*> GetSettingsInCategory(FName Category) const;

	/** Applies every registered setting (e.g. on startup or after a bulk load). */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ApplyAllSettings();

	/** Resets every registered setting to its default. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ResetAllSettings();

	/** True while any Apply-gated setting holds an uncommitted staged edit. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	bool HasPendingChanges() const;

	/** Commits every staged edit to its target. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ApplyPendingChanges();

	/** Discards every staged edit; each reverted setting broadcasts Reverted. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void RevertPendingChanges();

	/** True while any Apply-gated setting in Category holds an uncommitted staged edit. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	bool HasPendingChangesInCategory(FName Category) const;

	/** Commits staged edits for settings in Category. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ApplyPendingChangesInCategory(FName Category);

	/** Discards staged edits for settings in Category; each reverted setting broadcasts Reverted. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void RevertPendingChangesInCategory(FName Category);

	/** Every change of every registered setting, with its reason. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Game Settings")
	FOnSharedAnyGameSettingChanged OnAnySettingChanged;

	/** Registers a per-player copy of each setting in the given collection. */
	void RegisterCollection(const USharedGameSettingCollection* Collection);

private:
	/** Loads and registers the collections listed in USharedGameSettingsDeveloperSettings, in order. */
	void RegisterConfiguredCollections();

	/** Re-broadcasts an individual setting's change as OnAnySettingChanged. */
	UFUNCTION()
	void HandleSettingChanged(USharedGameSetting* ChangedSetting, ESharedGameSettingChangeReason Reason);

	/** The engine reverted the video mode on its own: every setting may now show a different value. */
	void HandleGameUserSettingsVideoReverted();

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<USharedGameSetting>> RegisteredSettings;

	TWeakObjectPtr<UGameUserSettings> BoundGameUserSettings;
	FDelegateHandle VideoModeRevertedHandle;
};
