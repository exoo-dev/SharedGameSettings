// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericWindowDefinition.h"
#include "SharedResolutionUtils.generated.h"

class UGameViewportClient;
struct FDisplayMetrics;

/** Display aspect ratios a project can offer, see USharedGameSettingsDeveloperSettings::AllowedAspectRatios. */
UENUM(BlueprintType)
enum class ESharedAspectRatio : uint8
{
	Ratio_4_3 UMETA(DisplayName = "4:3"),
	Ratio_16_10 UMETA(DisplayName = "16:10"),
	Ratio_16_9 UMETA(DisplayName = "16:9"),
	Ratio_21_9 UMETA(DisplayName = "21:9")
};

namespace SharedGameSettingsUtils
{
	/** Returns the current display metrics, from Slate's cache when available. */
	SHAREDGAMESETTINGS_API FDisplayMetrics GetDisplayMetrics();

	/** Returns the monitor holding the game window, else the one selected in UGameUserSettings or the closest valid one. */
	SHAREDGAMESETTINGS_API int32 GetCurrentMonitorIndex();

	/** Returns the monitor's native size, offered for Borderless and as its own resolution, even while a lower exclusive mode runs. */
	SHAREDGAMESETTINGS_API FIntPoint GetMonitorResolution(int32 MonitorIndex);

	/** Returns the monitor's current desktop size, which a borderless window fills. Falls back to the desktop resolution. */
	SHAREDGAMESETTINGS_API FIntPoint GetMonitorDesktopResolution(int32 MonitorIndex);

	/**
	 * Returns the monitor's supported fullscreen resolutions, ascending by area. INDEX_NONE uses the current monitor.
	 * Falls back to the current screen resolution if enumeration is unavailable.
	 * Successful queries are cached per monitor until the displays change.
	 */
	SHAREDGAMESETTINGS_API TArray<FIntPoint> GetSupportedResolutions(int32 MonitorIndex = INDEX_NONE);

	/** Drops the resolution cache and its display-change subscription. Called by the module on shutdown. */
	void ReleaseResolutionCache();

	/** Returns convenient window sizes for the monitor, ascending by area. INDEX_NONE uses the current monitor. */
	SHAREDGAMESETTINGS_API TArray<FIntPoint> GetConvenientWindowedResolutions(int32 MonitorIndex = INDEX_NONE);

	/**
	 * Returns the resolutions a window mode offers on the monitor, ascending by area: the monitor's size for borderless,
	 * otherwise its fullscreen modes or window sizes in the aspect ratio, without those wider than the gameplay limit.
	 * A filter that would leave no options is skipped, so the list is never empty.
	 */
	SHAREDGAMESETTINGS_API TArray<FIntPoint> GetResolutionsForWindowMode(EWindowMode::Type WindowMode, int32 MonitorIndex, TOptional<ESharedAspectRatio> AspectRatio);

	/** Formats a resolution as "1920 x 1080". */
	SHAREDGAMESETTINGS_API FText FormatResolution(const FIntPoint& Resolution);

	/** Returns the width divided by the height of the aspect ratio. */
	SHAREDGAMESETTINGS_API double GetAspectRatioValue(ESharedAspectRatio AspectRatio);

	/** Returns the allowed aspect ratios from the developer settings, in their configured order and never empty. */
	SHAREDGAMESETTINGS_API TArray<ESharedAspectRatio> GetAllowedAspectRatios();

	/** Returns the allowed aspect ratio closest to the size's, so sizes such as 1366 x 768 or 5:4 still get a ratio. */
	SHAREDGAMESETTINGS_API ESharedAspectRatio GetNearestAllowedAspectRatio(const FIntPoint& Size);

	/** True when the gameplay aspect ratio limit is on and the size is wider than the widest allowed aspect ratio. */
	SHAREDGAMESETTINGS_API bool IsWiderThanGameplayLimit(const FIntPoint& Size);

	/**
	 * Narrows each local player's view to the widest allowed aspect ratio when the gameplay limit is on.
	 * Call from UGameViewportClient::LayoutPlayers, after Super.
	 */
	SHAREDGAMESETTINGS_API void ApplyGameplayAspectRatioCap(UGameViewportClient* ViewportClient);
}
