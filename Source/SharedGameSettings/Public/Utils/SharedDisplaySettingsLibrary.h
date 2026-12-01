// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SharedDisplaySettingsLibrary.generated.h"

/** Blueprint access to the display-mode confirmation that follows applying the display settings. */
UCLASS()
class SHAREDGAMESETTINGS_API USharedDisplaySettingsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Keeps and saves the applied display mode; the UI owns confirmation. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Display")
	static void ConfirmDisplaySettings();

	/** Restores the last confirmed monitor, window mode and resolution, for example when a confirmation times out. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Display")
	static void RevertDisplaySettings();
};
