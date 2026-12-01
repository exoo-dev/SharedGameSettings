// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingAction_ResetToDefaults.h"

#include "Core/SharedGameSettingRegistry.h"
#include "Engine/LocalPlayer.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingAction_ResetToDefaults)

void USharedGameSettingAction_ResetToDefaults::ExecuteAction_Implementation()
{
	ULocalPlayer* Player = GetOwningPlayer();
	USharedGameSettingRegistry* Registry = IsValid(Player)
		? Player->GetSubsystem<USharedGameSettingRegistry>()
		: nullptr;
	if (!IsValid(Registry))
	{
		return;
	}

	Registry->ResetAllSettings();
	NotifyExecuted();
}
