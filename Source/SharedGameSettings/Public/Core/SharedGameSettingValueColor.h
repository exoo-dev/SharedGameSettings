// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingValueColor.generated.h"

/**
 * Base for color settings: UI accents, highlight colors, subtitle colors.
 *
 * Backends override GetValue/SetValue to read and write their target, nothing else; this class
 * stages, saves and notifies. User preferences store the color itself as one "#RRGGBBAA" string,
 * so a saved choice survives palette changes.
 */
UCLASS(Abstract, Blueprintable)
class SHAREDGAMESETTINGS_API USharedGameSettingValueColor : public USharedGameSetting
{
	GENERATED_BODY()

public:
	/** Value used by ResetToDefault and as the fallback when the target can't be read. */
	UPROPERTY(EditDefaultsOnly, Category = "Color")
	FLinearColor DefaultValue = FLinearColor::White;

	/** If false, every staged color is forced fully opaque. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Color")
	bool bAllowAlpha = false;

	/** Swatches the UI offers. Empty means the UI should allow free color editing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Color")
	TArray<FLinearColor> Palette;

	/** Target read hook: the current committed value. Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	FLinearColor GetValue() const;
	virtual FLinearColor GetValue_Implementation() const { return DefaultValue; }

	/** Target write hook: writes the value to the target only. The setting saves and notifies. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	void SetValue(FLinearColor NewValue);
	virtual void SetValue_Implementation(FLinearColor NewValue) {}

	/** The value ResetToDefault returns to. DefaultValue unless overridden. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	FLinearColor GetDefaultValue() const;
	virtual FLinearColor GetDefaultValue_Implementation() const { return DefaultValue; }

	//~ Begin USharedGameSetting
	virtual void ResetToDefault_Implementation() override { EditValue(GetDefaultValue(), true); }
	virtual bool HasPendingChange() const override { return PendingValue.IsSet(); }
	virtual void ApplyPendingChange() override;
	virtual void RevertPendingChange() override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSetting

	/** Value the UI should display: the staged edit if any, otherwise the committed value. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	FLinearColor GetDisplayValue() const { return PendingValue.IsSet() ? PendingValue.GetValue() : GetValue(); }

	/**
	 * UI entry point. Clamps each channel to 0-1 and drops alpha unless bAllowAlpha, then stages when
	 * Apply is required, otherwise writes, saves and notifies.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void StageValue(FLinearColor NewValue) { EditValue(NewValue, false); }

protected:
	/** Clamps, then stages or commits an edit, per bRequiresApply. bIsReset only changes the broadcast reason. */
	void EditValue(FLinearColor Value, bool bIsReset);

	/** Writes the value to the target, saves it if this setting is a user preference, and notifies. */
	void CommitValue(const FLinearColor& Value, ESharedGameSettingChangeReason Reason);

	/** Set while an Apply-gated edit is staged but not yet committed. */
	TOptional<FLinearColor> PendingValue;
};
