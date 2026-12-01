// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "Core/SharedGameSetting.h"
#include "SharedGameSettingWidget.generated.h"

class USharedGameSettingRegistry;

/** How a setting widget presents a setting that cannot be edited. */
UENUM(BlueprintType)
enum class ESharedGameSettingDisabledBehavior : uint8
{
	/** Keep the widget and its controls visible but disabled. */
	Disable,

	/** Disable the widget and collapse its optional SettingControl. */
	DisableAndCollapseControl,

	/** Collapse the whole widget. */
	Collapse
};

/** Binds one player setting to a Blueprint-owned layout without prescribing a control or appearance. */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Game Setting")
class SHAREDGAMESETTINGS_API USharedGameSettingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Changes the setting to resolve from the owning local player's registry. None clears the binding. */
	UFUNCTION(BlueprintSetter, Category = "SharedGameSettings|Widget")
	void SetSettingID(FName InSettingID);

	/** Identifier used to look up the player-specific setting. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Widget")
	FName GetSettingID() const { return SettingID; }

	/** Bound setting, or null if unresolved. Cast to its value type to read display values and stage edits. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Widget")
	USharedGameSetting* GetSetting() const { return Setting; }

	/** Resolves the setting again and asks Blueprint to refresh, including when no setting is found. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Widget")
	void RefreshSetting();

	/** False when no setting is bound or its edit condition fails; returns the disabled reason. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Widget")
	bool IsSettingEditable(FText& OutDisabledReason) const;

	/** True when the bound setting has an edit waiting for Apply. */
	UFUNCTION(BlueprintPure, Category = "SharedGameSettings|Widget")
	bool HasPendingChange() const;

	/** Requests the setting's default through its normal staging path. False when missing or not editable. */
	UFUNCTION(BlueprintCallable, Category = "SharedGameSettings|Widget")
	bool ResetSetting();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Read the setting's display value and metadata here; update controls through their silent setters. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedGameSettings|Widget")
	void OnSettingRefreshed();

	/** Setting represented by this widget; resolved separately for each owning local player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetSettingID, Category = "Shared Game Setting", meta = (ExposeOnSpawn = true))
	FName SettingID;

	/** Presentation applied when the setting is missing or its edit condition fails. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Game Setting", meta = (ExposeOnSpawn = true))
	ESharedGameSettingDisabledBehavior DisabledBehavior = ESharedGameSettingDisabledBehavior::Disable;

	/** Reason from the setting's edit condition, refreshed before OnSettingRefreshed. Empty without a setting. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shared Game Setting")
	FText DisabledReason;

	/** Optional control or container collapsed under DisableAndCollapseControl; any widget type is accepted. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SettingControl;

private:
	/**
	 * Other settings can affect edit conditions and available options, so refresh for every registry change.
	 * The refresh is deferred to the next tick: a slider drag can change a setting many times per frame.
	 */
	UFUNCTION()
	void HandleAnySettingChanged(USharedGameSetting* ChangedSetting, ESharedGameSettingChangeReason Reason);

	bool HandleDeferredRefresh(float DeltaTime);
	void CancelDeferredRefresh();
	void UnbindRegistry();
	void RefreshEditableState();
	void RestoreEditableState();

	UPROPERTY(Transient)
	TObjectPtr<USharedGameSetting> Setting;

	TWeakObjectPtr<USharedGameSettingRegistry> BoundRegistry;
	FTSTicker::FDelegateHandle DeferredRefreshHandle;
	bool bBindingActive = false;
	bool bDisabledStateApplied = false;
	bool bEnabledBeforeDisable = true;
	TOptional<ESlateVisibility> VisibilityBeforeCollapse;
	TOptional<ESlateVisibility> ControlVisibilityBeforeCollapse;
};
