// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingAction.h"
#include "SharedGameSettingAction_ResetToDefaults.generated.h"

/**
 * Action that resets every registered setting to its default through the owning player's registry.
 * Authored in the editor as "Action - Reset To Defaults".
 */
UCLASS(meta = (DisplayName = "Action - Reset to Defaults"))
class SHAREDGAMESETTINGS_API USharedGameSettingAction_ResetToDefaults : public USharedGameSettingAction
{
	GENERATED_BODY()

public:
	//~ Begin USharedGameSettingAction
	virtual void ExecuteAction_Implementation() override;
	//~ End USharedGameSettingAction
};
