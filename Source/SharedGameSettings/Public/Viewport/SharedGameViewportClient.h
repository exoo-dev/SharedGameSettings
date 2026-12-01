// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "SharedGameViewportClient.generated.h"

class SDPIScaler;

/** Presents Fullscreen gameplay at the selected resolution, with aspect-ratio bars and desktop-resolution UI. */
UCLASS()
class SHAREDGAMESETTINGS_API USharedGameViewportClient : public UGameViewportClient
{
	GENERATED_BODY()

public:
	//~ Begin UGameViewportClient
	virtual TSharedRef<FSceneViewport> CreateViewport(TSharedPtr<SViewport> InViewportWidget) override;
	virtual void RemoveAssociation(FViewport& InViewport) override;
	virtual void Tick(float DeltaTime) override;
	virtual void LayoutPlayers() override;
	//~ End UGameViewportClient

private:
	TOptional<FIntPoint> FullscreenTargetResolution;
	TSharedPtr<SDPIScaler> ViewportUIScaler;
	TSharedPtr<SWidget> ViewportUIContent;
};
