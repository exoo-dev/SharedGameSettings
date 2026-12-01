// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingAction.generated.h"

class USharedGameSettingAction;

/** Broadcast after an action setting runs, so the UI can refresh affected entries. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSharedGameSettingActionExecuted, USharedGameSettingAction* /*Action*/);

/**
 * Base for "button" settings that perform an operation instead of holding a value:
 * Reset to Defaults, Apply, enter key-rebinding, etc.
 *
 * Value-oriented overrides (ApplySetting/ResetToDefault) are intentionally no-ops here; the work
 * happens in ExecuteAction when the user activates the entry.
 */
UCLASS(Abstract, Blueprintable)
class SHAREDGAMESETTINGS_API USharedGameSettingAction : public USharedGameSetting
{
	GENERATED_BODY()

public:
	/** Runs the action. Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	void ExecuteAction();
	virtual void ExecuteAction_Implementation() {}

	/** Fired after ExecuteAction completes. */
	FOnSharedGameSettingActionExecuted OnActionExecuted;

protected:
	/** Broadcasts OnActionExecuted. Call at the end of an ExecuteAction override. */
	void NotifyExecuted() { OnActionExecuted.Broadcast(this); }
};
