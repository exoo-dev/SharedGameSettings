// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SharedGameSettingCollection.generated.h"

class USharedGameSetting;

/**
 * Editor-authored container for a group of settings.
 *
 * The Settings array is Instanced, so a designer adds a setting by picking a concrete
 * USharedGameSetting subclass from the dropdown and filling its properties in-place - no C++
 * needed to define individual settings. The registry discovers collections and registers a
 * per-player copy of each contained setting.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Shared Game Settings - Collection"))
class SHAREDGAMESETTINGS_API USharedGameSettingCollection : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The settings defined by this collection, authored inline. */
	UPROPERTY(EditAnywhere, Instanced, Category = "Game Settings Collection")
	TArray<TObjectPtr<USharedGameSetting>> Settings;
};
