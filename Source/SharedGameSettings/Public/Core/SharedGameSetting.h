// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SharedGameSetting.generated.h"

class ULocalPlayer;
class USharedGameSetting;
class USharedUserPreferencesSubsystem;

/** Why a setting broadcast a change. */
UENUM(BlueprintType)
enum class ESharedGameSettingChangeReason : uint8
{
	/** A staged edit, waiting for Apply. */
	Edited,

	/** A value was written to the target. */
	Applied,

	/** A staged edit was discarded. */
	Reverted,

	/** The setting went back to its default, staged or written. */
	Reset,

	/** The saved value was restored on load. */
	Loaded,

	/** The target changed outside the settings system, e.g. the engine reverting a video mode. */
	External
};

/** Broadcast whenever a setting's value or displayed value changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSharedGameSettingChanged, USharedGameSetting*, Setting, ESharedGameSettingChangeReason, Reason);

/**
 * Abstract base for a single, individual setting.
 *
 * Settings are authored as inline (Instanced) entries inside a USharedGameSettingCollection data
 * asset, so adding a setting that reuses an existing backend requires no C++ - a designer picks
 * a concrete subclass and fills its properties in the details panel. Settings are looked up by
 * SettingID; grouping into menu pages is a UI concern.
 *
 * Backends only read and write their target (the value types' Get/Set hooks). The value types own
 * the lifecycle - staging, Apply, Revert, Reset, saving - and broadcast every change with its reason.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew)
class SHAREDGAMESETTINGS_API USharedGameSetting : public UObject
{
	GENERATED_BODY()

public:
	/** Unique identifier for lookup and persistence keys. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	FName SettingID;

	/**
	 * Organisational category (e.g. "Graphics", "Audio"). Used for category-scoped operations like
	 * checking/applying/reverting pending changes when leaving a settings tab. Not a gameplay tag.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	FName SettingCategory;

	/** Display name shown by the settings UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	FText DisplayName;

	/** Longer description / tooltip shown by the settings UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting", meta = (MultiLine = true))
	FText Description;

	/**
	 * If true, edits are staged and only take effect when the registry commits them (Apply),
	 * and can be discarded (Revert). If false, edits apply immediately.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	bool bRequiresApply = false;

	/** Applying this setting requires confirmation, such as keeping a new display mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	bool bRequiresConfirmation = false;

	/**
	 * If true, this setting's value is persisted to the shared user-preferences JSON store and
	 * restored on load - no per-setting saver needed. Apply-to-gameplay stays the backend's job.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting")
	bool bIsUserPreference = false;

	/** Key used in the preferences store; falls back to SettingID when left empty. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Setting", meta = (EditCondition = "bIsUserPreference"))
	FName PreferenceKey;

	/** The effective preferences key (PreferenceKey, or SettingID when unset). */
	FName GetPreferenceKey() const { return PreferenceKey.IsNone() ? SettingID : PreferenceKey; }

	/** Loads and applies the persisted value, if this setting is a user preference. */
	virtual void LoadFromPreferences() {}

	/** Binds this per-player instance to its owning local player. Called once by the registry. */
	void Initialize(ULocalPlayer* InOwningPlayer);

	/** The local player this setting instance belongs to (settings are player-scoped). */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	ULocalPlayer* GetOwningPlayer() const { return OwningPlayer; }

	/** Pushes the current value to its target system (CVar, config, gameplay, ...). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ApplySetting();
	virtual void ApplySetting_Implementation() {}

	/**
	 * Returns to the default value through the normal edit path: staged when Apply is required,
	 * otherwise written and saved. Value types provide the default; override only for custom behaviour.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ResetToDefault();
	virtual void ResetToDefault_Implementation() {}

	/** Returns false (with a reason) to have the UI disable/grey-out this setting. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	bool IsEditable(FText& OutDisabledReason) const;
	virtual bool IsEditable_Implementation(FText& OutDisabledReason) const { return true; }

	//~ Pending-change (Apply/Revert) support. Only settings with bRequiresApply stage edits;
	//~ value bases implement these, actions and non-value settings keep the no-op defaults.
	/** True when this setting holds an uncommitted staged edit. */
	virtual bool HasPendingChange() const { return false; }

	/** Writes the staged edit to the target, saves it and clears it. */
	virtual void ApplyPendingChange() {}

	/** Discards the staged edit without applying it. */
	virtual void RevertPendingChange() {}

	/**
	 * Broadcasts OnSettingChanged. The value types already notify for their own changes; backends call
	 * this only when their target changed outside the settings system (Reason External).
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void NotifyChanged(ESharedGameSettingChangeReason Reason = ESharedGameSettingChangeReason::External);

	/** Every change to this setting, with its reason. Rows and dependent settings listen here. */
	UPROPERTY(BlueprintAssignable, Category = "Game Setting")
	FOnSharedGameSettingChanged OnSettingChanged;

protected:
	/** Resolves the shared user-preferences store via the outer game instance. */
	USharedUserPreferencesSubsystem* GetPreferences() const;

	/** Called at the end of Initialize once OwningPlayer is set. */
	virtual void OnInitialized() {}

	UPROPERTY(Transient)
	TObjectPtr<ULocalPlayer> OwningPlayer;
};
