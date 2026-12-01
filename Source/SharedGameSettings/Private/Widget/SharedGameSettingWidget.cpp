// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Widget/SharedGameSettingWidget.h"

#include "Core/SharedGameSettingRegistry.h"
#include "Engine/LocalPlayer.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingWidget)

void USharedGameSettingWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bBindingActive = true;
	RefreshSetting();
}

void USharedGameSettingWidget::NativeDestruct()
{
	bBindingActive = false;
	CancelDeferredRefresh();
	UnbindRegistry();
	RestoreEditableState();
	DisabledReason = FText::GetEmpty();
	Setting = nullptr;
	Super::NativeDestruct();
}

void USharedGameSettingWidget::SetSettingID(const FName InSettingID)
{
	SettingID = InSettingID;
	if (bBindingActive)
	{
		RefreshSetting();
	}
}

void USharedGameSettingWidget::RefreshSetting()
{
	if (!bBindingActive || IsDesignTime())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	USharedGameSettingRegistry* Registry = LocalPlayer && !SettingID.IsNone() ? LocalPlayer->GetSubsystem<USharedGameSettingRegistry>() : nullptr;
	if (BoundRegistry.Get() != Registry)
	{
		UnbindRegistry();
		if (Registry)
		{
			Registry->OnAnySettingChanged.AddUniqueDynamic(this, &ThisClass::HandleAnySettingChanged);
			BoundRegistry = Registry;
		}
	}

	Setting = Registry ? Registry->FindSettingByID(SettingID) : nullptr;
	RefreshEditableState();
	OnSettingRefreshed();
}

void USharedGameSettingWidget::RefreshEditableState()
{
	FText Reason;
	const bool bEditable = IsSettingEditable(Reason);
	DisabledReason = bEditable ? FText::GetEmpty() : Reason;
	if (bEditable)
	{
		RestoreEditableState();
		return;
	}

	// Capture once so repeated dependency refreshes do not cache the disabled state.
	if (!bDisabledStateApplied)
	{
		bEnabledBeforeDisable = GetIsEnabled();
		bDisabledStateApplied = true;
	}
	SetIsEnabled(false);

	if (DisabledBehavior == ESharedGameSettingDisabledBehavior::Collapse)
	{
		if (!VisibilityBeforeCollapse.IsSet())
		{
			VisibilityBeforeCollapse = GetVisibility();
		}
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (DisabledBehavior == ESharedGameSettingDisabledBehavior::DisableAndCollapseControl && SettingControl)
	{
		if (!ControlVisibilityBeforeCollapse.IsSet())
		{
			ControlVisibilityBeforeCollapse = SettingControl->GetVisibility();
		}
		SettingControl->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USharedGameSettingWidget::RestoreEditableState()
{
	if (!bDisabledStateApplied)
	{
		return;
	}

	bDisabledStateApplied = false;
	SetIsEnabled(bEnabledBeforeDisable);
	if (VisibilityBeforeCollapse.IsSet())
	{
		SetVisibility(VisibilityBeforeCollapse.GetValue());
		VisibilityBeforeCollapse.Reset();
	}
	if (ControlVisibilityBeforeCollapse.IsSet())
	{
		if (SettingControl)
		{
			SettingControl->SetVisibility(ControlVisibilityBeforeCollapse.GetValue());
		}
		ControlVisibilityBeforeCollapse.Reset();
	}
}

bool USharedGameSettingWidget::IsSettingEditable(FText& OutDisabledReason) const
{
	OutDisabledReason = FText::GetEmpty();
	return IsValid(Setting) && Setting->IsEditable(OutDisabledReason);
}

bool USharedGameSettingWidget::HasPendingChange() const
{
	return IsValid(Setting) && Setting->HasPendingChange();
}

bool USharedGameSettingWidget::ResetSetting()
{
	FText Reason;
	if (!IsSettingEditable(Reason))
	{
		return false;
	}

	Setting->ResetToDefault();
	return true;
}

void USharedGameSettingWidget::HandleAnySettingChanged(USharedGameSetting* ChangedSetting, ESharedGameSettingChangeReason Reason)
{
	// Coalesce: further changes this frame are covered by the refresh already queued.
	if (DeferredRefreshHandle.IsValid())
	{
		return;
	}

	// The core ticker keeps running while the game is paused, unlike world timers.
	DeferredRefreshHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::HandleDeferredRefresh));
}

bool USharedGameSettingWidget::HandleDeferredRefresh(float DeltaTime)
{
	DeferredRefreshHandle.Reset();
	RefreshSetting();
	return false;
}

void USharedGameSettingWidget::CancelDeferredRefresh()
{
	if (DeferredRefreshHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(DeferredRefreshHandle);
		DeferredRefreshHandle.Reset();
	}
}

void USharedGameSettingWidget::UnbindRegistry()
{
	if (USharedGameSettingRegistry* Registry = BoundRegistry.Get())
	{
		Registry->OnAnySettingChanged.RemoveDynamic(this, &ThisClass::HandleAnySettingChanged);
	}
	BoundRegistry.Reset();
}
