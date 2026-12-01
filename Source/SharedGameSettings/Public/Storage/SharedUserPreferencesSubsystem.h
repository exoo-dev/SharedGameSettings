// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "SharedUserPreferencesSubsystem.generated.h"

class FJsonObject;
class FJsonValue;

/**
 * Human-readable JSON store any system can read and write, keyed by name.
 * Settings flagged bIsUserPreference persist here automatically. Writes are coalesced and atomic,
 * to a file or to the platform save system depending on PreferencesStorageLocation.
 */
UCLASS()
class SHAREDGAMESETTINGS_API USharedUserPreferencesSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem

	/** Whether the store holds a value under this key, of any type. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Preferences")
	bool HasKey(FName Key) const;

	/** Returns DefaultValue when the key is absent or holds a non-numeric value. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	float GetNumber(FName Key, float DefaultValue = 0.0f) const;

	/** Writes the value and schedules a save. Replaces any existing value, whatever its type. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	void SetNumber(FName Key, float Value);

	/** Returns bDefaultValue when the key is absent or holds a non-boolean value. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	bool GetBool(FName Key, bool bDefaultValue = false) const;

	/** Writes the value and schedules a save. Replaces any existing value, whatever its type. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	void SetBool(FName Key, bool bValue);

	/** Returns DefaultValue when the key is absent or holds a non-string value. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	FString GetString(FName Key, const FString& DefaultValue = TEXT("")) const;

	/** Writes the value and schedules a save. Replaces any existing value, whatever its type. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	void SetString(FName Key, const FString& Value);

	/** Removes the key and schedules a save. Removing an absent key is harmless. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	void RemoveKey(FName Key);

	/** Marks the store dirty and schedules a save, honouring the project's flush mode. */
	void MarkDirty();

	/**
	 * Writes pending changes now and waits for them, instead of waiting for the coalesced save.
	 * Every Set/Remove already schedules one, so this is only needed before an expected shutdown.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Preferences")
	void Flush();

private:
	/** Absolute path of the preferences file. */
	static FString GetFilePath();

	/** True when the project stores preferences through the platform save system. */
	static bool UsesPlatformSave();

	/** Loads the document on first access (idempotent, init-order independent). */
	void EnsureLoaded() const;

	/** Reads the serialized document from the configured storage. False when nothing is stored. */
	bool ReadDocument(FString& OutContents) const;

	/** Serializes the document, or returns false. */
	bool SerializeDocument(FString& OutContents) const;

	/** Saves without blocking: async for the platform save system, a file write otherwise. */
	void SaveNow();

	/** Starts an ordered background save through the platform save system. */
	void SavePlatformAsync();

	bool HandleDeferredSave(float DeltaTime);

	/** Root JSON document. Mutable so const accessors can lazy-load. */
	mutable TSharedPtr<FJsonObject> Root;
	mutable bool bLoaded = false;
	bool bDirty = false;
	FTSTicker::FDelegateHandle DeferredSaveHandle;

	/** Platform saves still running; a final save must queue behind them rather than race them. */
	int32 PendingPlatformSaves = 0;
};
