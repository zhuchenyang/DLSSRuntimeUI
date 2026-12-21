// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FDLSSRuntimeUIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	struct IConsoleCommand* ToggleCommand = nullptr;
};
