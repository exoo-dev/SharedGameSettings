// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Viewport/SharedGameViewportClient.h"

#include "BuiltIn/SharedGameSettingValueDiscrete_WindowMode.h"
#include "Core/SharedGameSettingRegistry.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/UserInterfaceSettings.h"
#include "Slate/SceneViewport.h"
#include "Utils/SharedGameUserSettingsUtils.h"
#include "Utils/SharedResolutionUtils.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedGameViewportClient)

namespace SharedGameViewportClientPrivate
{
	static constexpr double AspectRatioTolerance = 0.01;

	/** The resolution picked for Fullscreen, which is presented in a borderless window of the monitor's size. */
	static TOptional<FIntPoint> GetFullscreenTargetResolution(const UGameViewportClient& ViewportClient)
	{
		const TSharedPtr<SWindow> Window = ViewportClient.GetWindow();
		const UGameUserSettings* Settings = SharedGameSettingsUtils::GetGameUserSettings();
		if (!Window || Window->GetWindowMode() != EWindowMode::WindowedFullscreen || !Settings || Settings->GetFullscreenMode() != EWindowMode::WindowedFullscreen)
		{
			return {};
		}

		const UGameInstance* GameInstance = ViewportClient.GetGameInstance();
		const ULocalPlayer* LocalPlayer = GameInstance ? GameInstance->GetFirstGamePlayer() : nullptr;
		const USharedGameSettingRegistry* Registry = LocalPlayer ? LocalPlayer->GetSubsystem<USharedGameSettingRegistry>() : nullptr;
		const USharedGameSettingValueDiscrete_WindowMode* WindowMode = Registry ? Registry->FindSetting<USharedGameSettingValueDiscrete_WindowMode>() : nullptr;
		if (!WindowMode || WindowMode->GetSelectedIndex() != 0)
		{
			return {};
		}

		const FIntPoint Resolution = Settings->GetScreenResolution();
		if (Resolution.X <= 0 || Resolution.Y <= 0)
		{
			return {};
		}

		return Resolution;
	}
}

TSharedRef<FSceneViewport> USharedGameViewportClient::CreateViewport(TSharedPtr<SViewport> InViewportWidget)
{
	if (InViewportWidget && !GIsEditor)
	{
		// FSceneViewport chooses its render-target path during construction.
		InViewportWidget->SetRenderDirectlyToWindow(false);
	}
	const TSharedRef<FSceneViewport> SceneViewport = Super::CreateViewport(InViewportWidget);
	if (InViewportWidget && !GIsEditor)
	{
		ViewportUIContent = InViewportWidget->GetContent();
		InViewportWidget->SetContent(SAssignNew(ViewportUIScaler, SDPIScaler)[ViewportUIContent.ToSharedRef()]);
	}
	return SceneViewport;
}

void USharedGameViewportClient::RemoveAssociation(FViewport& InViewport)
{
	if (&InViewport == Viewport)
	{
		if (const TSharedPtr<SViewport> ViewportWidget = GetGameViewportWidget(); ViewportWidget && ViewportUIContent)
		{
			ViewportWidget->SetContent(ViewportUIContent.ToSharedRef());
		}
		ViewportUIScaler.Reset();
		ViewportUIContent.Reset();
		FullscreenTargetResolution.Reset();
	}
	Super::RemoveAssociation(InViewport);
}

void USharedGameViewportClient::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const TSharedPtr<SWindow> GameWindow = GetWindow();
	if (!Viewport || !GameWindow || !ViewportUIScaler)
	{
		return;
	}

	FullscreenTargetResolution = SharedGameViewportClientPrivate::GetFullscreenTargetResolution(*this);
	if (!FullscreenTargetResolution)
	{
		if (Viewport->HasFixedSize())
		{
			Viewport->SetFixedViewportSize(0, 0);
		}
		ViewportUIScaler->SetDPIScale(1.0f);
		return;
	}

	const FVector2D OutputSize = GameWindow->GetClientSizeInScreen();
	if (OutputSize.X <= 0.0 || OutputSize.Y <= 0.0)
	{
		return;
	}

	const FIntPoint Target = FullscreenTargetResolution.GetValue();
	const double Scale = FMath::Min(OutputSize.X / Target.X, OutputSize.Y / Target.Y);
	// Include the bars in the texture so Slate and input keep using the full window geometry.
	const FIntPoint RenderSize(FMath::RoundToInt(OutputSize.X / Scale), FMath::RoundToInt(OutputSize.Y / Scale));
	if (!Viewport->HasFixedSize() || Viewport->GetSizeXY() != RenderSize)
	{
		Viewport->SetFixedViewportSize(RenderSize.X, RenderSize.Y);
	}

	// SGameLayerManager normally derives UI DPI from the scene viewport. Compensate only its Slate content,
	// which is still drawn into the desktop-sized backbuffer after the gameplay texture.
	const UUserInterfaceSettings* UISettings = GetDefault<UUserInterfaceSettings>();
	const float OutputDPI = UISettings->GetDPIScaleBasedOnSize(FIntPoint(FMath::RoundToInt(OutputSize.X), FMath::RoundToInt(OutputSize.Y)));
	const float RenderDPI = UISettings->GetDPIScaleBasedOnSize(Viewport->GetSizeXY());
	ViewportUIScaler->SetDPIScale(OutputDPI / RenderDPI);
}

void USharedGameViewportClient::LayoutPlayers()
{
	Super::LayoutPlayers();

	FVector2D ViewportSize;
	GetViewportSize(ViewportSize);
	if (FullscreenTargetResolution && ViewportSize.X > 0.0 && ViewportSize.Y > 0.0)
	{
		// Fit the picked aspect ratio inside the window, centred: pillarbox when narrower, letterbox when wider.
		const double AspectRatio = static_cast<double>(FullscreenTargetResolution->X) / FullscreenTargetResolution->Y;
		FVector2D Area = ViewportSize;
		if (ViewportSize.X / ViewportSize.Y > AspectRatio + SharedGameViewportClientPrivate::AspectRatioTolerance)
		{
			Area.X = ViewportSize.Y * AspectRatio;
		}
		else if (ViewportSize.X / ViewportSize.Y < AspectRatio - SharedGameViewportClientPrivate::AspectRatioTolerance)
		{
			Area.Y = ViewportSize.X / AspectRatio;
		}

		const FVector2D AreaFraction = Area / ViewportSize;
		const FVector2D AreaOrigin = (FVector2D(1.0) - AreaFraction) * 0.5;
		for (ULocalPlayer* LocalPlayer : GetOuterUEngine()->GetGamePlayers(this))
		{
			if (LocalPlayer && LocalPlayer->GetViewportClient() == this)
			{
				LocalPlayer->Origin = AreaOrigin + LocalPlayer->Origin * AreaFraction;
				LocalPlayer->Size *= AreaFraction;
			}
		}
	}

	// The competitive cap stays the ceiling on top of the picked ratio.
	SharedGameSettingsUtils::ApplyGameplayAspectRatioCap(this);
}
