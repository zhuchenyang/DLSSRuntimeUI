// Copyright ArchVizExplorer. All Rights Reserved.

#include "DLSSRuntimeUISubsystem.h"
#include "DLSSRuntimeUISettings.h"
#include "SDLSSRuntimeSettingsWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"

bool UDLSSRuntimeUISubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	return !IsRunningDedicatedServer();
}

void UDLSSRuntimeUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	WorldActorsInitHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(
		this, &UDLSSRuntimeUISubsystem::OnWorldInitializedActors);
	WorldTearDownHandle = FWorldDelegates::OnWorldBeginTearDown.AddUObject(
		this, &UDLSSRuntimeUISubsystem::OnWorldBeginTearDown);

	const UDLSSRuntimeUISettings* Settings = GetDefault<UDLSSRuntimeUISettings>();
	IConsoleVariable* EnableCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("dlss.RuntimeUI.Enable"));
	const bool bCVarEnabled = !EnableCVar || (EnableCVar->GetInt() != 0);

	if (Settings && Settings->bAutoShowOnGameStart && bCVarEnabled)
	{
		bPendingExpandOnMount = Settings->bStartPanelExpanded;
		MountTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &UDLSSRuntimeUISubsystem::HandleDeferredMountTicker), 0.1f);
	}
}

void UDLSSRuntimeUISubsystem::Deinitialize()
{
	if (MountTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(MountTickerHandle);
		MountTickerHandle.Reset();
	}

	if (WorldActorsInitHandle.IsValid())
	{
		FWorldDelegates::OnWorldInitializedActors.Remove(WorldActorsInitHandle);
		WorldActorsInitHandle.Reset();
	}

	if (WorldTearDownHandle.IsValid())
	{
		FWorldDelegates::OnWorldBeginTearDown.Remove(WorldTearDownHandle);
		WorldTearDownHandle.Reset();
	}

	RemoveFromViewport();
	Super::Deinitialize();
}

bool UDLSSRuntimeUISubsystem::HandleDeferredMountTicker(float DeltaTime)
{
	if (bExplicitlyHidden)
	{
		return false;
	}

	if (ViewportRootContainer.IsValid())
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return true;
	}

	UGameViewportClient* ViewportClient = GI->GetGameViewportClient();
	UWorld* World = GI->GetWorld();
	if (ViewportClient && World && World->IsGameWorld())
	{
		TryMountToViewport(bPendingExpandOnMount);
		return false;
	}

	return true;
}

void UDLSSRuntimeUISubsystem::OnWorldInitializedActors(const FActorsInitializedParams& Params)
{
	if (bExplicitlyHidden || ViewportRootContainer.IsValid())
	{
		return;
	}

	const UDLSSRuntimeUISettings* Settings = GetDefault<UDLSSRuntimeUISettings>();
	IConsoleVariable* EnableCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("dlss.RuntimeUI.Enable"));
	const bool bCVarEnabled = !EnableCVar || (EnableCVar->GetInt() != 0);

	if (Settings && Settings->bAutoShowOnGameStart && bCVarEnabled)
	{
		UGameInstance* GI = GetGameInstance();
		if (GI && Params.World && Params.World->GetGameInstance() == GI && Params.World->IsGameWorld())
		{
			TryMountToViewport(Settings->bStartPanelExpanded);
		}
	}
}

void UDLSSRuntimeUISubsystem::OnWorldBeginTearDown(UWorld* World)
{
	UGameInstance* GI = GetGameInstance();
	if (GI && World && World->GetGameInstance() == GI)
	{
		RemoveFromViewport();
	}
}

void UDLSSRuntimeUISubsystem::TryMountToViewport(bool bInitialExpand)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UGameViewportClient* ViewportClient = GI->GetGameViewportClient();
	if (!ViewportClient)
	{
		return;
	}

	if (!ViewportRootContainer.IsValid())
	{
		const UDLSSRuntimeUISettings* Settings = GetDefault<UDLSSRuntimeUISettings>();
		const bool bDefaultStatusOpen = Settings ? Settings->bDefaultStatusBarOpen : true;
		const int32 ZOrder = Settings ? Settings->ViewportZOrder : 50;

		SAssignNew(SettingsWidget, SDLSSRuntimeSettingsWidget)
			.WorldProvider(GI)
			.InitialExpanded(bInitialExpand)
			.InitialStatusBarOpen(bDefaultStatusOpen);

		ViewportRootContainer =
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.0f, 16.0f, 16.0f, 0.0f))
			[
				SettingsWidget.ToSharedRef()
			];

		ViewportClient->AddViewportWidgetContent(ViewportRootContainer.ToSharedRef(), ZOrder);
	}
	else if (SettingsWidget.IsValid())
	{
		SettingsWidget->SetDrawerExpanded(bInitialExpand);
	}
}

void UDLSSRuntimeUISubsystem::RemoveFromViewport()
{
	if (ViewportRootContainer.IsValid())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UGameViewportClient* ViewportClient = GI->GetGameViewportClient())
			{
				ViewportClient->RemoveViewportWidgetContent(ViewportRootContainer.ToSharedRef());
			}
		}
	}

	ViewportRootContainer.Reset();
	SettingsWidget.Reset();
}

void UDLSSRuntimeUISubsystem::ShowUI(bool bExpandPanel)
{
	bExplicitlyHidden = false;
	bPendingExpandOnMount = bExpandPanel;
	TryMountToViewport(bExpandPanel);
	if (SettingsWidget.IsValid() && bExpandPanel)
	{
		SettingsWidget->SetDrawerExpanded(true);
	}
}

void UDLSSRuntimeUISubsystem::HideUI()
{
	bExplicitlyHidden = true;
	RemoveFromViewport();
}

void UDLSSRuntimeUISubsystem::ToggleUI()
{
	if (!ViewportRootContainer.IsValid())
	{
		ShowUI(true);
		return;
	}

	if (SettingsWidget.IsValid())
	{
		SettingsWidget->ToggleDrawerExpanded();
	}
}

void UDLSSRuntimeUISubsystem::SetPanelExpanded(bool bExpanded)
{
	if (!ViewportRootContainer.IsValid())
	{
		ShowUI(bExpanded);
		return;
	}

	if (SettingsWidget.IsValid())
	{
		SettingsWidget->SetDrawerExpanded(bExpanded);
	}
}

bool UDLSSRuntimeUISubsystem::IsUIVisible() const
{
	return ViewportRootContainer.IsValid();
}

bool UDLSSRuntimeUISubsystem::IsPanelExpanded() const
{
	return SettingsWidget.IsValid() && SettingsWidget->IsDrawerExpanded();
}
