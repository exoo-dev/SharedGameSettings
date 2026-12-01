// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingValueBool.generated.h"

/**
 * Base for on/off settings (checkboxes, toggles): VSync, motion blur, hitmarkers.
 *
 * Backends override GetValue/SetValue to read and write their target, nothing else. The UI edits
 * through StageValue and reads GetDisplayValue; this class stages, saves and notifies.
 */
UCLASS(Abstract, Blueprintable)
class SHAREDGAMESETTINGS_API USharedGameSettingValueBool : public USharedGameSetting
{
	GENERATED_BODY()

public:
	/** Value used by ResetToDefault and as the fallback when the target can't be read. */
	UPROPERTY(EditDefaultsOnly, Category = "Default")
	bool bDefaultValue = false;

	/** Target read hook: the current committed value. Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	bool GetValue() const;
	virtual bool GetValue_Implementation() const { return bDefaultValue; }

	/** Target write hook: writes the value to the target only. The setting saves and notifies. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	void SetValue(bool bNewValue);
	virtual void SetValue_Implementation(bool bNewValue) {}

	/** The value ResetToDefault returns to. bDefaultValue unless overridden. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	bool GetDefaultValue() const;
	virtual bool GetDefaultValue_Implementation() const { return bDefaultValue; }

	//~ Begin USharedGameSetting
	virtual void ResetToDefault_Implementation() override { EditValue(GetDefaultValue(), true); }
	virtual bool HasPendingChange() const override { return PendingValue.IsSet(); }
	virtual void ApplyPendingChange() override;
	virtual void RevertPendingChange() override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSetting

	/** Value the UI should display: the staged edit if any, otherwise the committed value. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	bool GetDisplayValue() const { return PendingValue.IsSet() ? PendingValue.GetValue() : GetValue(); }

	/** UI entry point: stages the edit when Apply is required, otherwise writes, saves and notifies. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void StageValue(bool bNewValue) { EditValue(bNewValue, false); }

	/** Convenience flip of the displayed value. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void ToggleValue() { StageValue(!GetDisplayValue()); }

protected:
	/** Stages or commits an edit, per bRequiresApply. bIsReset only changes the broadcast reason. */
	void EditValue(bool bValue, bool bIsReset);

	/** Writes the value to the target, saves it if this setting is a user preference, and notifies. */
	void CommitValue(bool bValue, ESharedGameSettingChangeReason Reason);

	/** Set while an Apply-gated edit is staged but not yet committed. */
	TOptional<bool> PendingValue;
};
