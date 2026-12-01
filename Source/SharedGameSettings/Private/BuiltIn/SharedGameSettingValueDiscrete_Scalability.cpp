// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "BuiltIn/SharedGameSettingValueDiscrete_Scalability.h"

#include "Utils/SharedGameUserSettingsUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameSettingValueDiscrete_Scalability)

#define LOCTEXT_NAMESPACE "SharedSettings"

int32 USharedGameSettingValueDiscrete_Scalability::GetGroupQuality() const
{
	const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return DefaultIndex;
	}

	switch (Group)
	{
	case ESharedScalabilityGroup::Overall:            return Settings->GetOverallScalabilityLevel();
	case ESharedScalabilityGroup::ViewDistance:       return Settings->GetViewDistanceQuality();
	case ESharedScalabilityGroup::Shadows:            return Settings->GetShadowQuality();
	case ESharedScalabilityGroup::GlobalIllumination: return Settings->GetGlobalIlluminationQuality();
	case ESharedScalabilityGroup::Reflections:        return Settings->GetReflectionQuality();
	case ESharedScalabilityGroup::AntiAliasing:       return Settings->GetAntiAliasingQuality();
	case ESharedScalabilityGroup::Textures:           return Settings->GetTextureQuality();
	case ESharedScalabilityGroup::Effects:            return Settings->GetVisualEffectQuality();
	case ESharedScalabilityGroup::PostProcess:        return Settings->GetPostProcessingQuality();
	case ESharedScalabilityGroup::Foliage:            return Settings->GetFoliageQuality();
	case ESharedScalabilityGroup::Shading:            return Settings->GetShadingQuality();
	case ESharedScalabilityGroup::Landscape:          return Settings->GetLandscapeQuality();
	default:                                          return DefaultIndex;
	}
}

void USharedGameSettingValueDiscrete_Scalability::SetGroupQuality(int32 Level)
{
	UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
	if (!Settings)
	{
		return;
	}

	switch (Group)
	{
	case ESharedScalabilityGroup::Overall:            Settings->SetOverallScalabilityLevel(Level); break;
	case ESharedScalabilityGroup::ViewDistance:       Settings->SetViewDistanceQuality(Level); break;
	case ESharedScalabilityGroup::Shadows:            Settings->SetShadowQuality(Level); break;
	case ESharedScalabilityGroup::GlobalIllumination: Settings->SetGlobalIlluminationQuality(Level); break;
	case ESharedScalabilityGroup::Reflections:        Settings->SetReflectionQuality(Level); break;
	case ESharedScalabilityGroup::AntiAliasing:       Settings->SetAntiAliasingQuality(Level); break;
	case ESharedScalabilityGroup::Textures:           Settings->SetTextureQuality(Level); break;
	case ESharedScalabilityGroup::Effects:            Settings->SetVisualEffectQuality(Level); break;
	case ESharedScalabilityGroup::PostProcess:        Settings->SetPostProcessingQuality(Level); break;
	case ESharedScalabilityGroup::Foliage:            Settings->SetFoliageQuality(Level); break;
	case ESharedScalabilityGroup::Shading:            Settings->SetShadingQuality(Level); break;
	case ESharedScalabilityGroup::Landscape:          Settings->SetLandscapeQuality(Level); break;
	default: break;
	}
}

int32 USharedGameSettingValueDiscrete_Scalability::GetSelectedIndex_Implementation() const
{
	const int32 NumOptions = GetOptions().Num();
	const int32 Level = GetGroupQuality();

	// Overall returns -1 when groups are mixed ("custom"); map anything out of range to the default.
	if (Level < 0 || Level >= NumOptions)
	{
		return FMath::Clamp(DefaultIndex, 0, FMath::Max(0, NumOptions - 1));
	}
	return Level;
}

void USharedGameSettingValueDiscrete_Scalability::SetSelectedIndex_Implementation(int32 Index)
{
	const int32 NumOptions = GetOptions().Num();
	if (Index < 0 || Index >= NumOptions)
	{
		return;
	}

	SetGroupQuality(Index);

	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}

TArray<FText> USharedGameSettingValueDiscrete_Scalability::GetOptions_Implementation() const
{
	if (QualityLabels.Num() > 0)
	{
		return QualityLabels;
	}

	return {
		LOCTEXT("ScalabilityLow", "Low"),
		LOCTEXT("ScalabilityMedium", "Medium"),
		LOCTEXT("ScalabilityHigh", "High"),
		LOCTEXT("ScalabilityEpic", "Epic"),
		LOCTEXT("ScalabilityCinematic", "Cinematic")
	};
}

void USharedGameSettingValueDiscrete_Scalability::ApplySetting_Implementation()
{
	// Values already live in UGameUserSettings (loaded from ini at startup); ensure they are committed.
	if (UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
	}
}

int32 USharedGameSettingValueDiscrete_Scalability::GetDefaultIndex_Implementation() const
{
	return DefaultIndex;
}

#undef LOCTEXT_NAMESPACE
