// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingValueScalar.generated.h"

/**
 * Base for continuous numeric settings (sliders): FOV, volume, sensitivity, gamma.
 *
 * Backends override GetValue/SetValue to read and write their target, nothing else. The UI edits
 * through StageValue and reads GetDisplayValue; this class clamps, stages, saves and notifies.
 */
UCLASS(Abstract, Blueprintable)
class SHAREDGAMESETTINGS_API USharedGameSettingValueScalar : public USharedGameSetting
{
	GENERATED_BODY()

public:
	/** Minimum accepted value (inclusive). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Scalar")
	float MinValue = 0.0f;

	/** Maximum accepted value (inclusive). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Scalar")
	float MaxValue = 1.0f;

	/** Increment the UI should step by. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Scalar")
	float StepSize = 0.1f;

	/** Value used by ResetToDefault and as the fallback when the target can't be read. */
	UPROPERTY(EditDefaultsOnly, Category = "Scalar")
	float DefaultValue = 1.0f;

	/** Target read hook: the current committed value. Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	float GetValue() const;
	virtual float GetValue_Implementation() const { return DefaultValue; }

	/** Target write hook: writes the value to the target only. The setting saves and notifies. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	void SetValue(float NewValue);
	virtual void SetValue_Implementation(float NewValue) {}

	/** The value ResetToDefault returns to. DefaultValue unless overridden. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	float GetDefaultValue() const;
	virtual float GetDefaultValue_Implementation() const { return DefaultValue; }

	//~ Begin USharedGameSetting
	virtual void ResetToDefault_Implementation() override { EditValue(GetDefaultValue(), true); }
	virtual bool HasPendingChange() const override { return PendingValue.IsSet(); }
	virtual void ApplyPendingChange() override;
	virtual void RevertPendingChange() override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSetting

	/** Value the UI should display: the staged edit if any, otherwise the committed value. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	float GetDisplayValue() const { return PendingValue.IsSet() ? PendingValue.GetValue() : GetValue(); }

	/** UI entry point: clamps, then stages when Apply is required, otherwise writes, saves and notifies. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void StageValue(float NewValue) { EditValue(NewValue, false); }

protected:
	/** Clamps, then stages or commits an edit, per bRequiresApply. bIsReset only changes the broadcast reason. */
	void EditValue(float Value, bool bIsReset);

	/** Writes the value to the target, saves it if this setting is a user preference, and notifies. */
	void CommitValue(float Value, ESharedGameSettingChangeReason Reason);

	/** Set while an Apply-gated edit is staged but not yet committed. */
	TOptional<float> PendingValue;
};
