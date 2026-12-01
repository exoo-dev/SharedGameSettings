// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_FrameRateLimit.h"

#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_FrameRateLimit)

#define LOCTEXT_NAMESPACE "SharedSettings"

TArray<FSharedFrameRateLimitOption> USharedGameSettingValueDiscrete_FrameRateLimit::GetEffectiveOptions() const
{
	if (Options.Num() > 0)
	{
		return Options;
	}

	return {
		{ LOCTEXT("FrameRate30", "30 FPS"), 30.0f },
		{ LOCTEXT("FrameRate60", "60 FPS"), 60.0f },
		{ LOCTEXT("FrameRate120", "120 FPS"), 120.0f },
		{ LOCTEXT("FrameRate144", "144 FPS"), 144.0f },
		{ LOCTEXT("FrameRate240", "240 FPS"), 240.0f },
		{ LOCTEXT("FrameRateUnlimited", "Unlimited"), 0.0f }
	};
}

int32 USharedGameSettingValueDiscrete_FrameRateLimit::GetSelectedIndex_Implementation() const
{
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return DefaultIndex;
	}

	const TArray<FSharedFrameRateLimitOption> EffectiveOptions = GetEffectiveOptions();
	const float CurrentLimit = Settings->GetFrameRateLimit();
	for (int32 Index = 0; Index < EffectiveOptions.Num(); ++Index)
	{
		if (FMath::IsNearlyEqual(EffectiveOptions[Index].Limit, CurrentLimit))
		{
			return Index;
		}
	}
	return DefaultIndex;
}

void USharedGameSettingValueDiscrete_FrameRateLimit::SetSelectedIndex_Implementation(int32 Index)
{
	const TArray<FSharedFrameRateLimitOption> EffectiveOptions = GetEffectiveOptions();
	if (!EffectiveOptions.IsValidIndex(Index))
	{
		return;
	}

	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->SetFrameRateLimit(EffectiveOptions[Index].Limit);
		Settings->ApplySettings(false);
	}
}

TArray<FText> USharedGameSettingValueDiscrete_FrameRateLimit::GetOptions_Implementation() const
{
	TArray<FText> Labels;
	for (const FSharedFrameRateLimitOption& Option : GetEffectiveOptions())
	{
		Labels.Add(Option.Label);
	}
	return Labels;
}

void USharedGameSettingValueDiscrete_FrameRateLimit::ApplySetting_Implementation()
{
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}

int32 USharedGameSettingValueDiscrete_FrameRateLimit::GetDefaultIndex_Implementation() const
{
	return DefaultIndex;
}

#undef LOCTEXT_NAMESPACE
