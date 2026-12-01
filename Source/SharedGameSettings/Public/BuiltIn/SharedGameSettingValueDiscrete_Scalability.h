// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SharedGameSettingValueDiscrete.h"
#include "SharedGameSettingValueDiscrete_Scalability.generated.h"

/** Which scalability quality this setting drives on UGameUserSettings. */
UENUM(BlueprintType)
enum class ESharedScalabilityGroup : uint8
{
	Overall,
	ViewDistance,
	Shadows,
	GlobalIllumination,
	Reflections,
	AntiAliasing,
	Textures,
	Effects,
	PostProcess,
	Foliage,
	Shading,
	Landscape
};

/**
 * Discrete quality setting backed by UGameUserSettings scalability (0..N).
 *
 * A single class covers the overall preset and every individual group - pick the group in the
 * details panel. Values are staged into UGameUserSettings then committed via ApplySettings, which
 * also persists them to GameUserSettings.ini.
 */
UCLASS(meta = (DisplayName = "Video - Scalability Quality"))
class SHAREDGAMESETTINGS_API USharedGameSettingValueDiscrete_Scalability : public USharedGameSettingValueDiscrete
{
	GENERATED_BODY()

public:
	/** Which quality group this setting controls. */
	UPROPERTY(EditDefaultsOnly, Category = "Scalability")
	ESharedScalabilityGroup Group = ESharedScalabilityGroup::Overall;

	/** Display labels per quality level, low to high. If empty, a Low..Cinematic default is used. */
	UPROPERTY(EditDefaultsOnly, Category = "Scalability")
	TArray<FText> QualityLabels;

	/** Quality level applied by ResetToDefault and when the current level is out of range. */
	UPROPERTY(EditDefaultsOnly, Category = "Scalability")
	int32 DefaultIndex = 3;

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
	/** Reads the current quality level for Group from UGameUserSettings. */
	int32 GetGroupQuality() const;

	/** Stages a quality level for Group into UGameUserSettings (no commit). */
	void SetGroupQuality(int32 Level);
};
