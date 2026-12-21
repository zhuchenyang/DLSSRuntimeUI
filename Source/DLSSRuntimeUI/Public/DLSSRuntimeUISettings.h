// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DLSSRuntimeUISettings.generated.h"

/**
 * Project settings for the standalone NVIDIA DLSS Runtime UI overlay.
 * Accessible under Project Settings -> Plugins -> DLSS Runtime UI.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "DLSS Runtime UI"))
class DLSSRUNTIMEUI_API UDLSSRuntimeUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDLSSRuntimeUISettings();

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** Automatically mount the DLSS Runtime UI entry button when a Game or PIE session starts. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	bool bAutoShowOnGameStart = true;

	/** Viewport Z-Order when attached to UGameViewportClient. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	int32 ViewportZOrder = 50;

	/** Whether the Real-Time Status Monitor section starts expanded. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	bool bDefaultStatusBarOpen = true;

	/** Whether the main settings drawer starts expanded on launch (if false, only the top-right toggle button is shown). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	bool bStartPanelExpanded = false;
};
