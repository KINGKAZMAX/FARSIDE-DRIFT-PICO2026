// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class FARSIDEDRIFTCORE_API FFarsideDriftCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
