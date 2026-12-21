// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UClass;
class UWorld;

struct FDLSSModeOption
{
	FString EnumName;
	FString DisplayName;
	int64 EnumValue = 0;
};

struct FDLSSBadgeState
{
	FString Label;
	bool bSupported = false;
	bool bActive = false;
	FString Tooltip;
};

struct FDLSSRuntimeSnapshot
{
	// Frame timing & FG output
	float EngineFPS = 0.0f;
	float FrameMs = 0.0f;
	float FGOutputFPS = 0.0f;
	int32 FGFramesPresented = 1;
	bool bFGActiveAndGenerating = false;

	// Resolution & screen percentage
	int32 ViewportW = 0;
	int32 ViewportH = 0;
	int32 RenderW = 0;
	int32 RenderH = 0;
	float ScreenPercentage = 100.0f;

	// Reflex telemetry
	bool bReflexSupported = false;
	float ReflexTotalMs = 0.0f;
	float ReflexGameMs = 0.0f;
	float ReflexRenderMs = 0.0f;

	// Feature availability & active states
	bool bDLSSPluginPresent = false;
	bool bStreamlineDLSSGPresent = false;
	bool bStreamlineReflexPresent = false;
	bool bStreamlineDeepDVCPresent = false;
	bool bNISPluginPresent = false;

	bool bSRSupported = false;
	bool bSRActive = false;
	bool bRRSupported = false;
	bool bRRActive = false;
	bool bFGSupported = false;
	bool bFGActive = false;
	bool bReflexActive = false;
	bool bReflexBoost = false;
	bool bNISSupported = false;
	bool bNISActive = false;
	bool bDeepDVCSupported = false;
	bool bDeepDVCActive = false;
	bool bHardwareRTSupported = false;
	bool bHardwareRTActive = false;
	bool bVSyncSupported = false;
	bool bVSyncActive = false;

	// Current mode enum names
	FString CurrentSRModeName;
	FString CurrentFGModeName;
	FString CurrentReflexModeName;
	FString CurrentNISModeName;
	FString CurrentDeepDVCModeName;

	// Current scalar parameters
	float CurrentNISSharpness = 0.0f;
	float CurrentNISCustomPct = 100.0f;
	float CurrentDeepDVCIntensity = 0.5f;
	float CurrentDeepDVCSaturation = 0.5f;
	float CurrentMaxFPS = 0.0f;

	// 8 Badges: SR, RR, FG, Reflex, NIS, DeepDVC, HardwareRT, VSync
	TArray<FDLSSBadgeState> Badges;
};

/**
 * Reflection + CVar bridge to NVIDIA DLSS, DLSS-RR, Streamline DLSS-G, Reflex, DeepDVC, and NIS plugins.
 * Has zero compile/link dependency on any NVIDIA plugin module.
 */
class FDLSSRuntimeBridge
{
public:
	FDLSSRuntimeBridge();

	void RefreshLibraryClasses();

	// Supported mode queries (filtered by what the installed NVIDIA plugin + hardware support)
	void GetSupportedSRModes(TArray<FDLSSModeOption>& OutOptions) const;
	void GetSupportedFGModes(TArray<FDLSSModeOption>& OutOptions) const;
	void GetSupportedReflexModes(TArray<FDLSSModeOption>& OutOptions) const;
	void GetSupportedNISModes(TArray<FDLSSModeOption>& OutOptions) const;

	// Snapshot query
	void GatherSnapshot(UWorld* World, FDLSSRuntimeSnapshot& OutSnapshot, float InDeltaSeconds = 0.0f);

	// Feature setters
	void SetSRMode(const FString& EnumName, int64 EnumValue, const FVector2D& ScreenRes);
	void NotifyManualScreenPercentageChanged(float NewScreenPercentage);
	void SetRREnabled(bool bEnabled);
	void SetFGMode(const FString& EnumName, int64 EnumValue);
	void SetReflexMode(const FString& EnumName, int64 EnumValue);
	void SetNISMode(const FString& EnumName, int64 EnumValue);
	void SetNISSharpness(float Sharpness);
	void SetNISCustomScreenPercentage(float Percentage);
	void SetDeepDVCEnabled(bool bEnabled);
	void SetDeepDVCIntensity(float Intensity);
	void SetDeepDVCSaturationBoost(float Saturation);

	// Console variable helpers
	static bool DoesCVarExist(const TCHAR* Name);
	static int32 GetCVarInt(const TCHAR* Name, int32 DefaultVal = 0);
	static float GetCVarFloat(const TCHAR* Name, float DefaultVal = 0.0f);
	static void SetCVarInt(const TCHAR* Name, int32 Value);
	static void SetCVarFloat(const TCHAR* Name, float Value);

	// Actions
	void ResetAllToDefaults(UWorld* World, const FVector2D& ScreenRes);
	static void ExecStatCommand(UWorld* World, const TCHAR* Command);

private:
	UClass* FindOrLoadLibraryClass(const TCHAR* ShortName, const TCHAR* ScriptPath) const;

	bool CallBoolGetter(UClass* LibClass, const TCHAR* FuncName, bool DefaultVal = false) const;
	void CallVoidBoolSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, bool Value) const;
	float CallFloatGetter(UClass* LibClass, const TCHAR* FuncName, float DefaultVal = 0.0f) const;
	void CallVoidFloatSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, float Value) const;
	bool CallEnumGetter(UClass* LibClass, const TCHAR* FuncName, int64& OutValue, FString& OutEnumName) const;
	void CallVoidEnumSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, int64 Value, const FString& EnumName) const;
	bool CallEnumArrayGetter(UClass* LibClass, const TCHAR* FuncName, TArray<TPair<int64, FString>>& OutValues) const;
	bool CallSupportStatusGetter(UClass* LibClass, const TCHAR* FuncName, FString& OutEnumName) const;

	static FString TranslateSupportReason(const FString& SupportEnumName, bool bPluginPresent);
	static FString TranslateSRModeName(const FString& EnumName);
	static FString TranslateFGModeName(const FString& EnumName);
	static FString TranslateReflexModeName(const FString& EnumName);
	static FString TranslateNISModeName(const FString& EnumName);
	static FString FormatShortFGMode(const FString& EnumName);
	FString InferSRModeFromScreenPercentage(float ScreenPct) const;

private:
	mutable TWeakObjectPtr<UClass> DLSSLibClass;
	mutable TWeakObjectPtr<UClass> DLSSGLibClass;
	mutable TWeakObjectPtr<UClass> ReflexLibClass;
	mutable TWeakObjectPtr<UClass> DeepDVCLibClass;
	mutable TWeakObjectPtr<UClass> NISLibClass;

	FString LastSelectedSRModeName;
	float LastSetSRScreenPct = -1.0f;

	FString LastSelectedNISModeName;
	float TrackedNISCustomPct = 100.0f;

	float SmoothedFPS = 0.0f;
	float SmoothedFrameMs = 16.6f;
};
