// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#include "FarsideDriftCoreModule.h"
#include "FarsideDriftTypes.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogFarsideDrift);

void FFarsideDriftCoreModule::StartupModule()
{
#if FARSIDEDRIFT_ANDROID_VULKAN
	UE_LOG(LogFarsideDrift, Log, TEXT("FarsideDriftCore module started [Android ARM64 Vulkan / PICO OpenXR]."));
#else
	UE_LOG(LogFarsideDrift, Log, TEXT("FarsideDriftCore module started [Win64 / OpenXR & Desktop -nohmd]."));
#endif
}

void FFarsideDriftCoreModule::ShutdownModule()
{
	UE_LOG(LogFarsideDrift, Log, TEXT("FarsideDriftCore module shut down cleanly."));
}

#ifndef FARSIDEDRIFT_IS_PRIMARY_MODULE
#define FARSIDEDRIFT_IS_PRIMARY_MODULE 0
#endif

#if FARSIDEDRIFT_IS_PRIMARY_MODULE
IMPLEMENT_PRIMARY_GAME_MODULE(FFarsideDriftCoreModule, FarsideDriftCore, "FarsideDriftCore");
#else
IMPLEMENT_GAME_MODULE(FFarsideDriftCoreModule, FarsideDriftCore);
#endif
