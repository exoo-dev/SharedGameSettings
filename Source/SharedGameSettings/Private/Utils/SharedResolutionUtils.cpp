// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Utils/SharedResolutionUtils.h"

#include "Core/SharedGameSettingsDeveloperSettings.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"
#include "Internationalization/Text.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utils/SharedGameUserSettingsUtils.h"
#include "Widgets/SWindow.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedResolutionUtils)

namespace SharedResolutionUtilsPrivate
{
	// Ratios this close count as equal, which absorbs rounded sizes such as 1366 x 768.
	static constexpr double AspectRatioTolerance = 0.01;

	static int32 GetGameWindowMonitorIndex(const FDisplayMetrics& DisplayMetrics)
	{
		const TSharedPtr<SWindow> Window = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (!Window.IsValid())
		{
			return INDEX_NONE;
		}

		const FVector2D WindowCenter = Window->GetPositionInScreen() + Window->GetSizeInScreen() * 0.5;
		for (int32 Index = 0; Index < DisplayMetrics.MonitorInfo.Num(); ++Index)
		{
			const FPlatformRect& DisplayRect = DisplayMetrics.MonitorInfo[Index].DisplayRect;
			if (WindowCenter.X >= DisplayRect.Left && WindowCenter.X < DisplayRect.Right && WindowCenter.Y >= DisplayRect.Top && WindowCenter.Y < DisplayRect.Bottom)
			{
				return Index;
			}
		}

		return INDEX_NONE;
	}

	static int32 GetCurrentMonitorIndex(const FDisplayMetrics& DisplayMetrics)
	{
		// The window can sit elsewhere than the saved monitor, e.g. after being dragged in windowed mode.
		if (const int32 WindowMonitorIndex = GetGameWindowMonitorIndex(DisplayMetrics); WindowMonitorIndex != INDEX_NONE)
		{
			return WindowMonitorIndex;
		}

		if (const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings())
		{
			return DisplayMetrics.GetClosestMonitorFromIDAndIndex(Settings->GetDisplayID(), Settings->GetDisplayIndex());
		}

		return DisplayMetrics.GetClosestMonitorFromIDAndIndex(FString(), INDEX_NONE);
	}

	static int32 ResolveMonitorIndex(const FDisplayMetrics& DisplayMetrics, const int32 MonitorIndex)
	{
		return MonitorIndex == INDEX_NONE ? GetCurrentMonitorIndex(DisplayMetrics) : MonitorIndex;
	}

	static double GetSizeAspectRatio(const FIntPoint& Size)
	{
		return Size.Y > 0 ? static_cast<double>(Size.X) / Size.Y : 0.0;
	}

	static double GetWidestAllowedAspectRatio()
	{
		double WidestAspectRatio = 0.0;
		for (const ESharedAspectRatio AspectRatio : SharedGameSettingsUtils::GetAllowedAspectRatios())
		{
			WidestAspectRatio = FMath::Max(WidestAspectRatio, SharedGameSettingsUtils::GetAspectRatioValue(AspectRatio));
		}

		return WidestAspectRatio;
	}

	static void GenerateConvenientWindowedResolutions(const int32 WorkAreaWidth, const int32 WorkAreaHeight, TArray<FIntPoint>& OutResolutions)
	{
		const bool bPortrait = WorkAreaWidth < WorkAreaHeight;
		static constexpr double Scales[] =
		{
			3.0 / 6.0,
			4.0 / 6.0,
			4.5 / 6.0,
			5.0 / 6.0
		};
		static constexpr double HeightToWidthRatios[] =
		{
			9.0 / 16.0,
			10.0 / 16.0,
			12.0 / 16.0
		};
		static constexpr int32 MinWidth = 1280;
		static constexpr int32 MinHeight = 720;

		for (const double Scale : Scales)
		{
			for (const double HeightToWidthRatio : HeightToWidthRatios)
			{
				double TargetWidth;
				double TargetHeight;

				if (bPortrait)
				{
					TargetHeight = FMath::RoundToDouble(WorkAreaHeight * Scale);
					TargetWidth = TargetHeight * HeightToWidthRatio;
				}
				else
				{
					TargetWidth = FMath::RoundToDouble(WorkAreaWidth * Scale);
					TargetHeight = TargetWidth * HeightToWidthRatio;
				}

				if (TargetWidth < WorkAreaWidth && TargetHeight < WorkAreaHeight &&
					TargetWidth >= MinWidth && TargetHeight >= MinHeight)
				{
					OutResolutions.AddUnique(FIntPoint(FMath::RoundToInt(TargetWidth), FMath::RoundToInt(TargetHeight)));
				}
			}
		}

		if (OutResolutions.IsEmpty())
		{
			if (WorkAreaWidth > MinWidth && WorkAreaHeight > MinHeight)
			{
				OutResolutions.Add(FIntPoint(MinWidth, MinHeight));
			}
			else if (WorkAreaWidth > 0 && WorkAreaHeight > 0)
			{
				OutResolutions.Add(FIntPoint(
					FMath::RoundToInt(WorkAreaWidth * Scales[UE_ARRAY_COUNT(Scales) - 1]),
					FMath::RoundToInt(WorkAreaHeight * Scales[UE_ARRAY_COUNT(Scales) - 1])));
			}
		}
	}

	static void SortResolutions(TArray<FIntPoint>& Resolutions)
	{
		Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B)
		{
			const int64 AreaA = static_cast<int64>(A.X) * A.Y;
			const int64 AreaB = static_cast<int64>(B.X) * B.Y;
			return AreaA == AreaB ? A.X < B.X : AreaA < AreaB;
		});
	}

	/** Display modes per resolved monitor index; the driver query is slow and only changes with the displays. */
	struct FResolutionCache
	{
		TMap<int32, TArray<FIntPoint>> ByMonitor;
		TWeakPtr<GenericApplication> Application;
		FDelegateHandle DisplayMetricsChangedHandle;
	};

	static FResolutionCache& GetResolutionCache()
	{
		static FResolutionCache Cache;
		return Cache;
	}

	static void HandleDisplayMetricsChanged(const FDisplayMetrics& DisplayMetrics)
	{
		GetResolutionCache().ByMonitor.Reset();
	}

	/** Subscribes to display changes on first use; returns false when nothing can invalidate the cache. */
	static bool BindResolutionCache()
	{
		FResolutionCache& Cache = GetResolutionCache();
		if (Cache.Application.IsValid())
		{
			return true;
		}

		const TSharedPtr<GenericApplication> Application = FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetPlatformApplication() : nullptr;
		if (!Application.IsValid())
		{
			return false;
		}

		Cache.ByMonitor.Reset();
		Cache.Application = Application;
		Cache.DisplayMetricsChangedHandle = Application->OnDisplayMetricsChanged().AddStatic(&HandleDisplayMetricsChanged);
		return true;
	}
}

void SharedGameSettingsUtils::ReleaseResolutionCache()
{
	SharedResolutionUtilsPrivate::FResolutionCache& Cache = SharedResolutionUtilsPrivate::GetResolutionCache();
	if (const TSharedPtr<GenericApplication> Application = Cache.Application.Pin())
	{
		Application->OnDisplayMetricsChanged().Remove(Cache.DisplayMetricsChangedHandle);
	}
	Cache = SharedResolutionUtilsPrivate::FResolutionCache();
}

FDisplayMetrics SharedGameSettingsUtils::GetDisplayMetrics()
{
	FDisplayMetrics DisplayMetrics;
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetCachedDisplayMetrics(DisplayMetrics);
	}
	else
	{
		FDisplayMetrics::RebuildDisplayMetrics(DisplayMetrics);
	}

	return DisplayMetrics;
}

int32 SharedGameSettingsUtils::GetCurrentMonitorIndex()
{
	return SharedResolutionUtilsPrivate::GetCurrentMonitorIndex(GetDisplayMetrics());
}

FIntPoint SharedGameSettingsUtils::GetMonitorResolution(const int32 MonitorIndex)
{
	const FDisplayMetrics DisplayMetrics = GetDisplayMetrics();
	if (DisplayMetrics.MonitorInfo.IsValidIndex(MonitorIndex))
	{
		// The display rect follows a temporary exclusive fullscreen mode, so prefer the native size.
		const FMonitorInfo& Monitor = DisplayMetrics.MonitorInfo[MonitorIndex];
		if (Monitor.NativeWidth > 0 && Monitor.NativeHeight > 0)
		{
			return FIntPoint(Monitor.NativeWidth, Monitor.NativeHeight);
		}

		return FIntPoint(Monitor.DisplayRect.Right - Monitor.DisplayRect.Left, Monitor.DisplayRect.Bottom - Monitor.DisplayRect.Top);
	}

	const UGameUserSettings* Settings = GetGameUserSettings();
	return Settings ? Settings->GetDesktopResolution() : FIntPoint::ZeroValue;
}

FIntPoint SharedGameSettingsUtils::GetMonitorDesktopResolution(const int32 MonitorIndex)
{
	const FDisplayMetrics DisplayMetrics = GetDisplayMetrics();
	if (DisplayMetrics.MonitorInfo.IsValidIndex(MonitorIndex))
	{
		const FPlatformRect& DisplayRect = DisplayMetrics.MonitorInfo[MonitorIndex].DisplayRect;
		return FIntPoint(DisplayRect.Right - DisplayRect.Left, DisplayRect.Bottom - DisplayRect.Top);
	}

	const UGameUserSettings* Settings = GetGameUserSettings();
	return Settings ? Settings->GetDesktopResolution() : FIntPoint::ZeroValue;
}

TArray<FIntPoint> SharedGameSettingsUtils::GetSupportedResolutions(const int32 MonitorIndex)
{
	const FDisplayMetrics DisplayMetrics = GetDisplayMetrics();
	const int32 ResolvedMonitorIndex = SharedResolutionUtilsPrivate::ResolveMonitorIndex(DisplayMetrics, MonitorIndex);

	const bool bCacheable = SharedResolutionUtilsPrivate::BindResolutionCache();
	TMap<int32, TArray<FIntPoint>>& CachedResolutions = SharedResolutionUtilsPrivate::GetResolutionCache().ByMonitor;
	if (const TArray<FIntPoint>* Cached = bCacheable ? CachedResolutions.Find(ResolvedMonitorIndex) : nullptr)
	{
		return *Cached;
	}

	FScreenResolutionArray NativeResolutions;
	bool bQuerySucceeded = false;
	if (DisplayMetrics.MonitorInfo.IsValidIndex(ResolvedMonitorIndex))
	{
		bQuerySucceeded = RHIGetAvailableResolutionsForDisplay(NativeResolutions, true, DisplayMetrics.MonitorInfo[ResolvedMonitorIndex].NativeHandle);
	}
	else
	{
		bQuerySucceeded = RHIGetAvailableResolutions(NativeResolutions, true);
	}

	TArray<FIntPoint> Resolutions;
	if (bQuerySucceeded)
	{
		const uint32 MinHeight = UKismetSystemLibrary::GetMinYResolutionForUI();
		uint32 LargestHeight = 0;

		for (const FScreenResolutionRHI& Resolution : NativeResolutions)
		{
			LargestHeight = FMath::Max(LargestHeight, Resolution.Height);
			if (Resolution.Height >= MinHeight)
			{
				Resolutions.AddUnique(FIntPoint(Resolution.Width, Resolution.Height));
			}
		}

		if (Resolutions.IsEmpty())
		{
			for (const FScreenResolutionRHI& Resolution : NativeResolutions)
			{
				if (Resolution.Height == LargestHeight)
				{
					Resolutions.AddUnique(FIntPoint(Resolution.Width, Resolution.Height));
				}
			}
		}
	}

	if (Resolutions.IsEmpty())
	{
		// Fall back to the current resolution so the option list is never empty. Not cached, so a later query can succeed.
		if (const UGameUserSettings* Settings = GetGameUserSettings())
		{
			Resolutions.Add(Settings->GetScreenResolution());
		}
		return Resolutions;
	}

	SharedResolutionUtilsPrivate::SortResolutions(Resolutions);

	if (bCacheable)
	{
		CachedResolutions.Add(ResolvedMonitorIndex, Resolutions);
	}
	return Resolutions;
}

TArray<FIntPoint> SharedGameSettingsUtils::GetConvenientWindowedResolutions(const int32 MonitorIndex)
{
	const FDisplayMetrics DisplayMetrics = GetDisplayMetrics();
	const int32 ResolvedMonitorIndex = SharedResolutionUtilsPrivate::ResolveMonitorIndex(DisplayMetrics, MonitorIndex);

	TArray<FIntPoint> Resolutions;
	if (DisplayMetrics.MonitorInfo.IsValidIndex(ResolvedMonitorIndex))
	{
		const FPlatformRect& WorkArea = DisplayMetrics.MonitorInfo[ResolvedMonitorIndex].WorkArea;
		SharedResolutionUtilsPrivate::GenerateConvenientWindowedResolutions(WorkArea.Right - WorkArea.Left, WorkArea.Bottom - WorkArea.Top, Resolutions);
	}

	if (Resolutions.IsEmpty())
	{
		UKismetSystemLibrary::GetConvenientWindowedResolutions(Resolutions);
	}

	SharedResolutionUtilsPrivate::SortResolutions(Resolutions);
	return Resolutions;
}

TArray<FIntPoint> SharedGameSettingsUtils::GetResolutionsForWindowMode(const EWindowMode::Type WindowMode, const int32 MonitorIndex, const TOptional<ESharedAspectRatio> AspectRatio)
{
	if (WindowMode == EWindowMode::WindowedFullscreen)
	{
		return { GetMonitorResolution(MonitorIndex) };
	}

	const TArray<FIntPoint> Candidates = WindowMode == EWindowMode::Windowed ? GetConvenientWindowedResolutions(MonitorIndex) : GetSupportedResolutions(MonitorIndex);

	// Loosen the filters one at a time, never both at once, so the setting always has options to show and apply.
	TArray<FIntPoint> WithinLimit = Candidates.FilterByPredicate([](const FIntPoint& Resolution) { return !IsWiderThanGameplayLimit(Resolution); });
	if (WithinLimit.IsEmpty())
	{
		WithinLimit = Candidates;
	}

	if (!AspectRatio.IsSet())
	{
		return WithinLimit;
	}

	const TArray<FIntPoint> Resolutions = WithinLimit.FilterByPredicate([&AspectRatio](const FIntPoint& Resolution) { return GetNearestAllowedAspectRatio(Resolution) == AspectRatio.GetValue(); });
	return Resolutions.IsEmpty() ? WithinLimit : Resolutions;
}

FText SharedGameSettingsUtils::FormatResolution(const FIntPoint& Resolution)
{
	return FText::FromString(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y));
}

double SharedGameSettingsUtils::GetAspectRatioValue(const ESharedAspectRatio AspectRatio)
{
	switch (AspectRatio)
	{
	case ESharedAspectRatio::Ratio_4_3:
		return 4.0 / 3.0;

	case ESharedAspectRatio::Ratio_16_10:
		return 16.0 / 10.0;

	case ESharedAspectRatio::Ratio_21_9:
		return 21.0 / 9.0;

	case ESharedAspectRatio::Ratio_16_9:
	default:
		return 16.0 / 9.0;
	}
}

TArray<ESharedAspectRatio> SharedGameSettingsUtils::GetAllowedAspectRatios()
{
	TArray<ESharedAspectRatio> AspectRatios;
	for (const ESharedAspectRatio AspectRatio : GetDefault<USharedGameSettingsDeveloperSettings>()->AllowedAspectRatios)
	{
		AspectRatios.AddUnique(AspectRatio);
	}

	if (AspectRatios.IsEmpty())
	{
		AspectRatios.Add(ESharedAspectRatio::Ratio_16_9);
	}

	return AspectRatios;
}

ESharedAspectRatio SharedGameSettingsUtils::GetNearestAllowedAspectRatio(const FIntPoint& Size)
{
	const TArray<ESharedAspectRatio> AspectRatios = GetAllowedAspectRatios();
	const double SizeAspectRatio = SharedResolutionUtilsPrivate::GetSizeAspectRatio(Size);

	ESharedAspectRatio NearestAspectRatio = AspectRatios[0];
	double NearestDistance = TNumericLimits<double>::Max();
	for (const ESharedAspectRatio AspectRatio : AspectRatios)
	{
		const double Distance = FMath::Abs(GetAspectRatioValue(AspectRatio) - SizeAspectRatio);
		if (Distance < NearestDistance)
		{
			NearestAspectRatio = AspectRatio;
			NearestDistance = Distance;
		}
	}

	return NearestAspectRatio;
}

bool SharedGameSettingsUtils::IsWiderThanGameplayLimit(const FIntPoint& Size)
{
	if (!GetDefault<USharedGameSettingsDeveloperSettings>()->bLimitGameplayAspectRatio)
	{
		return false;
	}

	const double WidestAspectRatio = SharedResolutionUtilsPrivate::GetWidestAllowedAspectRatio();
	return SharedResolutionUtilsPrivate::GetSizeAspectRatio(Size) > WidestAspectRatio + SharedResolutionUtilsPrivate::AspectRatioTolerance;
}

void SharedGameSettingsUtils::ApplyGameplayAspectRatioCap(UGameViewportClient* ViewportClient)
{
	if (!ViewportClient || !GetDefault<USharedGameSettingsDeveloperSettings>()->bLimitGameplayAspectRatio)
	{
		return;
	}

	FVector2D ViewportSize;
	ViewportClient->GetViewportSize(ViewportSize);
	if (ViewportSize.X <= 0.0 || ViewportSize.Y <= 0.0)
	{
		return;
	}

	const double WidestAspectRatio = SharedResolutionUtilsPrivate::GetWidestAllowedAspectRatio();
	for (ULocalPlayer* LocalPlayer : ViewportClient->GetOuterUEngine()->GetGamePlayers(ViewportClient))
	{
		if (!LocalPlayer || LocalPlayer->GetViewportClient() != ViewportClient)
		{
			continue;
		}

		const double PlayerWidth = LocalPlayer->Size.X * ViewportSize.X;
		const double PlayerHeight = LocalPlayer->Size.Y * ViewportSize.Y;
		if (PlayerHeight <= 0.0 || PlayerWidth / PlayerHeight <= WidestAspectRatio + SharedResolutionUtilsPrivate::AspectRatioTolerance)
		{
			continue;
		}

		// Narrow the view around its centre, so a wider screen shows bars instead of more of the world.
		const double CappedSizeX = LocalPlayer->Size.X * WidestAspectRatio * PlayerHeight / PlayerWidth;
		LocalPlayer->Origin.X += (LocalPlayer->Size.X - CappedSizeX) * 0.5;
		LocalPlayer->Size.X = CappedSizeX;
	}
}
