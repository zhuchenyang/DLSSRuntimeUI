// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "DLSSRuntimeUISubsystem.generated.h"

class SDLSSRuntimeSettingsWidget;
class SWidget;

/**
 * Manages the lifetime and viewport mounting of the pure-Slate DLSS Runtime Settings UI.
 */
UCLASS()
class DLSSRUNTIMEUI_API UDLSSRuntimeUISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI")
	void ShowUI(bool bExpandPanel = false);

	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI")
	void HideUI();

	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI")
	void ToggleUI();

	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI")
	void SetPanelExpanded(bool bExpanded);

	UFUNCTION(BlueprintPure, Category = "DLSS Runtime UI")
	bool IsUIVisible() const;

	UFUNCTION(BlueprintPure, Category = "DLSS Runtime UI")
	bool IsPanelExpanded() const;

private:
	bool HandleDeferredMountTicker(float DeltaTime);
	void OnWorldInitializedActors(const struct FActorsInitializedParams& Params);
	void OnWorldBeginTearDown(UWorld* World);
	void TryMountToViewport(bool bInitialExpand);
	void RemoveFromViewport();

private:
	TSharedPtr<SDLSSRuntimeSettingsWidget> SettingsWidget;
	TSharedPtr<SWidget> ViewportRootContainer;
	FTSTicker::FDelegateHandle MountTickerHandle;
	FDelegateHandle WorldActorsInitHandle;
	FDelegateHandle WorldTearDownHandle;
	bool bPendingExpandOnMount = false;
	bool bExplicitlyHidden = false;
};
