// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedGameSettings.h"
#include "SharedGameSettingsLog.h"
#include "Utils/SharedResolutionUtils.h"

DEFINE_LOG_CATEGORY(LogSharedGameSettings);

#define LOCTEXT_NAMESPACE "FSharedGameSettingsModule"

void FSharedGameSettingsModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FSharedGameSettingsModule::ShutdownModule()
{
	SharedGameSettingsUtils::ReleaseResolutionCache();
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FSharedGameSettingsModule, SharedGameSettings)
