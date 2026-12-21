// Copyright ArchVizExplorer. All Rights Reserved.

#include "DLSSRuntimeUIModule.h"
#include "DLSSRuntimeUIStyle.h"
#include "DLSSRuntimeUISubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "FDLSSRuntimeUIModule"

static TAutoConsoleVariable<int32> CVarDLSSRuntimeUIEnable(
	TEXT("dlss.RuntimeUI.Enable"),
	1,
	TEXT("Enable (1) or disable (0) automatic mounting of the DLSS Runtime UI overlay in Game/PIE."),
	ECVF_Default);

void FDLSSRuntimeUIModule::StartupModule()
{
	FDLSSRuntimeUIStyle::Initialize();

	ToggleCommand = IConsoleManager::Get().RegisterConsoleCommand(
		TEXT("dlss.RuntimeUI.Toggle"),
		TEXT("Toggle the DLSS Runtime Settings UI drawer."),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			if (!GEngine)
			{
				return;
			}
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.World();
				if (World && World->IsGameWorld())
				{
					if (UGameInstance* GI = World->GetGameInstance())
					{
						if (UDLSSRuntimeUISubsystem* Sub = GI->GetSubsystem<UDLSSRuntimeUISubsystem>())
						{
							Sub->ToggleUI();
							break;
						}
					}
				}
			}
		}),
		ECVF_Default);
}

void FDLSSRuntimeUIModule::ShutdownModule()
{
	if (ToggleCommand)
	{
		IConsoleManager::Get().UnregisterConsoleObject(ToggleCommand);
		ToggleCommand = nullptr;
	}

	FDLSSRuntimeUIStyle::Shutdown();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FDLSSRuntimeUIModule, DLSSRuntimeUI)
