// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DLSSRuntimeUILibrary.generated.h"

/**
 * Blueprint helper functions to show, hide, or toggle the DLSS Runtime UI overlay.
 */
UCLASS()
class DLSSRUNTIMEUI_API UDLSSRuntimeUILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Show the DLSS Runtime UI overlay (and optionally expand the drawer). */
	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI", meta = (WorldContext = "WorldContextObject"))
	static void ShowDLSSRuntimeUI(const UObject* WorldContextObject, bool bExpandPanel = false);

	/** Hide the entire DLSS Runtime UI overlay (including the top-right entry button). */
	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI", meta = (WorldContext = "WorldContextObject"))
	static void HideDLSSRuntimeUI(const UObject* WorldContextObject);

	/** Toggle visibility of the DLSS Runtime UI drawer (auto-mounts the overlay if needed). */
	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI", meta = (WorldContext = "WorldContextObject"))
	static void ToggleDLSSRuntimeUI(const UObject* WorldContextObject);

	/** Explicitly expand or collapse the DLSS Runtime UI drawer. */
	UFUNCTION(BlueprintCallable, Category = "DLSS Runtime UI", meta = (WorldContext = "WorldContextObject"))
	static void SetDLSSRuntimeUIPanelExpanded(const UObject* WorldContextObject, bool bExpanded);

	/** Returns true if the DLSS Runtime UI drawer is currently expanded. */
	UFUNCTION(BlueprintPure, Category = "DLSS Runtime UI", meta = (WorldContext = "WorldContextObject"))
	static bool IsDLSSRuntimeUIPanelExpanded(const UObject* WorldContextObject);
};
