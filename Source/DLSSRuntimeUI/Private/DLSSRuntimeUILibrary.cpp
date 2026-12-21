// Copyright ArchVizExplorer. All Rights Reserved.

#include "DLSSRuntimeUILibrary.h"
#include "DLSSRuntimeUISubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace DLSSRuntimeUILibrary_Private
{
	UDLSSRuntimeUISubsystem* ResolveSubsystem(const UObject* WorldContextObject)
	{
		if (!GEngine)
		{
			return nullptr;
		}

		UWorld* World = WorldContextObject ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
		if (!World || !World->IsGameWorld())
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World() && Context.World()->IsGameWorld())
				{
					World = Context.World();
					break;
				}
			}
		}

		if (World)
		{
			if (UGameInstance* GI = World->GetGameInstance())
			{
				return GI->GetSubsystem<UDLSSRuntimeUISubsystem>();
			}
		}
		return nullptr;
	}
}

void UDLSSRuntimeUILibrary::ShowDLSSRuntimeUI(const UObject* WorldContextObject, bool bExpandPanel)
{
	if (UDLSSRuntimeUISubsystem* Sub = DLSSRuntimeUILibrary_Private::ResolveSubsystem(WorldContextObject))
	{
		Sub->ShowUI(bExpandPanel);
	}
}

void UDLSSRuntimeUILibrary::HideDLSSRuntimeUI(const UObject* WorldContextObject)
{
	if (UDLSSRuntimeUISubsystem* Sub = DLSSRuntimeUILibrary_Private::ResolveSubsystem(WorldContextObject))
	{
		Sub->HideUI();
	}
}

void UDLSSRuntimeUILibrary::ToggleDLSSRuntimeUI(const UObject* WorldContextObject)
{
	if (UDLSSRuntimeUISubsystem* Sub = DLSSRuntimeUILibrary_Private::ResolveSubsystem(WorldContextObject))
	{
		Sub->ToggleUI();
	}
}

void UDLSSRuntimeUILibrary::SetDLSSRuntimeUIPanelExpanded(const UObject* WorldContextObject, bool bExpanded)
{
	if (UDLSSRuntimeUISubsystem* Sub = DLSSRuntimeUILibrary_Private::ResolveSubsystem(WorldContextObject))
	{
		Sub->SetPanelExpanded(bExpanded);
	}
}

bool UDLSSRuntimeUILibrary::IsDLSSRuntimeUIPanelExpanded(const UObject* WorldContextObject)
{
	if (UDLSSRuntimeUISubsystem* Sub = DLSSRuntimeUILibrary_Private::ResolveSubsystem(WorldContextObject))
	{
		return Sub->IsPanelExpanded();
	}
	return false;
}
