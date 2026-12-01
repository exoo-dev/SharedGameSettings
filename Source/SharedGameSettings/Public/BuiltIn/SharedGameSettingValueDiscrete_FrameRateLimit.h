// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueDiscrete.h"
#include "SharedGameSettingValueDiscrete_FrameRateLimit.generated.h"

/** One frame-rate-limit option: a label paired with the limit in FPS (0 = unlimited). */
USTRUCT(BlueprintType)
struct FSharedFrameRateLimitOption
{
	GENERATED_BODY()

	/** Text shown in the UI (e.g. "60 FPS", "Unlimited"). */
	UPROPERTY(EditDefaultsOnly, Category = "Option")
	FText Label;

	/** Frame-rate limit in FPS; 0 means unlimited. */
	UPROPERTY(EditDefaultsOnly, Category = "Option")
	float Limit = 0.0f;
};

/**
 * Frame-rate limit setting backed by UGameUserSettings.
 *
 * Options default to 30/60/120/144/240/Unlimited when left empty. Staged via SetFrameRateLimit
 * then committed with ApplySettings.
 */
UCLASS(meta = (DisplayName = "Video - Frame Rate Limit"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_FrameRateLimit : public USharedGameSettingValueDiscrete
{
	GENERATED_BODY()

public:
	/** Selectable limits; if empty, a 30..Unlimited default set is used. */
	UPROPERTY(EditDefaultsOnly, Category = "Frame Rate")
	TArray<FSharedFrameRateLimitOption> Options;

	/** Option index applied by ResetToDefault and when the current limit matches none. */
	UPROPERTY(EditDefaultsOnly, Category = "Frame Rate")
	int32 DefaultIndex = 0;

	//~ Begin USharedGameSettingValueDiscrete
	virtual int32 GetSelectedIndex_Implementation() const override;
	virtual void SetSelectedIndex_Implementation(int32 Index) override;
	virtual TArray<FText> GetOptions_Implementation() const override;
	virtual int32 GetDefaultIndex_Implementation() const override;
	//~ End USharedGameSettingValueDiscrete

	//~ Begin USharedGameSetting
	virtual void ApplySetting_Implementation() override;
	//~ End USharedGameSetting

private:
	/** Returns the configured options, or the built-in defaults when none are authored. */
	TArray<FSharedFrameRateLimitOption> GetEffectiveOptions() const;
};
