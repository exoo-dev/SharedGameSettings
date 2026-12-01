// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"

namespace SharedGameSettingsUtils
{
	/** Returns the engine's global UGameUserSettings, or nullptr if unavailable. */
	inline UGameUserSettings* GetGameUserSettings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}
}
