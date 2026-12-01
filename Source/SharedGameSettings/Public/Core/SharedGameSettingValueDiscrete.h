// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingValueDiscrete.generated.h"

/**
 * Base for settings that pick one option from a discrete list (dropdowns, toggles, quality levels).
 *
 * Backends override GetSelectedIndex/SetSelectedIndex/GetOptions to read and write their target,
 * and GetDefaultIndex for reset. The UI edits through StageSelectedIndex and reads GetDisplayIndex;
 * this class stages, saves and notifies. Dynamic lists (resolutions, monitors) come from GetOptions.
 */
UCLASS(Abstract, Blueprintable)
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete : public USharedGameSetting
{
	GENERATED_BODY()

public:
	/** Target read hook: index of the currently committed option. Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	int32 GetSelectedIndex() const;
	virtual int32 GetSelectedIndex_Implementation() const { return 0; }

	/** Target write hook: selects the option on the target only. The setting saves and notifies. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	void SetSelectedIndex(int32 Index);
	virtual void SetSelectedIndex_Implementation(int32 Index) {}

	/** The ordered, display-ready set of options (may be built dynamically). Override in C++ or Blueprint. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SharedGameSettings|Setting")
	TArray<FText> GetOptions() const;
	virtual TArray<FText> GetOptions_Implementation() const { return {}; }

	/** The option ResetToDefault returns to. Override in C++ or Blueprint; 0 by default. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedGameSettings|Setting")
	int32 GetDefaultIndex() const;
	virtual int32 GetDefaultIndex_Implementation() const { return 0; }

	//~ Begin USharedGameSetting
	virtual void ResetToDefault_Implementation() override { EditIndex(GetDefaultIndex(), true); }
	virtual bool HasPendingChange() const override { return PendingIndex.IsSet(); }
	virtual void ApplyPendingChange() override;
	virtual void RevertPendingChange() override;
	virtual void LoadFromPreferences() override;
	//~ End USharedGameSetting

	/** Index the UI should display: the staged edit if any, otherwise the committed index. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Setting")
	int32 GetDisplayIndex() const { return PendingIndex.IsSet() ? PendingIndex.GetValue() : GetSelectedIndex(); }

	/** UI entry point: stages the edit when Apply is required, otherwise writes, saves and notifies. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Setting")
	void StageSelectedIndex(int32 Index) { EditIndex(Index, false); }

protected:
	/** Stages or commits an edit, per bRequiresApply. bIsReset only changes the broadcast reason. */
	void EditIndex(int32 Index, bool bIsReset);

	/** Writes the selection to the target, saves it if this setting is a user preference, and notifies. */
	void CommitIndex(int32 Index, ESharedGameSettingChangeReason Reason);

	/** Set while an Apply-gated selection is staged but not yet committed. */
	TOptional<int32> PendingIndex;
};
