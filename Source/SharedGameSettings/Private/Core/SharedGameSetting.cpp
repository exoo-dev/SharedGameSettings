// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Core/SharedGameSetting.h"

#include "Engine/LocalPlayer.h"
#include "Storage/SharedUserPreferencesSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSetting)

void USharedGameSetting::Initialize(ULocalPlayer* InOwningPlayer)
{
	OwningPlayer = InOwningPlayer;
	OnInitialized();
}

void USharedGameSetting::NotifyChanged(ESharedGameSettingChangeReason Reason)
{
	OnSettingChanged.Broadcast(this, Reason);
}

USharedUserPreferencesSubsystem* USharedGameSetting::GetPreferences() const
{
	return OwningPlayer ? OwningPlayer->GetSubsystem<USharedUserPreferencesSubsystem>() : nullptr;
}
