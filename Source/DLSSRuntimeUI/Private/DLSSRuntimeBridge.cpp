// Copyright ArchVizExplorer. All Rights Reserved.

#include "DLSSRuntimeBridge.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "SceneInterface.h"
#include "UnrealClient.h"
#include "UObject/Class.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace DLSSBridge_Private
{
	const FProperty* FindReturnProp(const UFunction* Func)
	{
		if (!Func)
		{
			return nullptr;
		}
		if (const FProperty* Ret = Func->GetReturnProperty())
		{
			return Ret;
		}
		for (TFieldIterator<FProperty> It(Func); It; ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				return *It;
			}
		}
		return nullptr;
	}

	const FProperty* FindInputParam(const UFunction* Func, const TCHAR* PreferredName)
	{
		if (!Func)
		{
			return nullptr;
		}
		if (PreferredName)
		{
			if (const FProperty* Found = Func->FindPropertyByName(PreferredName))
			{
				return Found;
			}
		}
		for (TFieldIterator<FProperty> It(Func); It; ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm))
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool ReadEnumPropValue(const FProperty* Prop, const void* Container, int64& OutVal, FString& OutName)
	{
		if (!Prop || !Container)
		{
			return false;
		}

		if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
		{
			const void* ValPtr = EnumProp->ContainerPtrToValuePtr<void>(Container);
			OutVal = EnumProp->GetUnderlyingProperty()->GetSignedIntPropertyValue(ValPtr);
			if (const UEnum* Enum = EnumProp->GetEnum())
			{
				OutName = Enum->GetNameStringByValue(OutVal);
			}
			return true;
		}

		if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
		{
			const void* ValPtr = ByteProp->ContainerPtrToValuePtr<void>(Container);
			OutVal = static_cast<int64>(ByteProp->GetPropertyValue(ValPtr));
			if (const UEnum* Enum = ByteProp->Enum)
			{
				OutName = Enum->GetNameStringByValue(OutVal);
			}
			return true;
		}

		return false;
	}

	bool WriteEnumPropValue(const FProperty* Prop, void* Container, int64 Value, const FString& EnumName)
	{
		if (!Prop || !Container)
		{
			return false;
		}

		if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
		{
			int64 ResolvedVal = Value;
			if (!EnumName.IsEmpty() && EnumProp->GetEnum())
			{
				const int64 Found = EnumProp->GetEnum()->GetValueByNameString(EnumName);
				if (Found != INDEX_NONE)
				{
					ResolvedVal = Found;
				}
			}
			void* ValPtr = EnumProp->ContainerPtrToValuePtr<void>(Container);
			EnumProp->GetUnderlyingProperty()->SetIntPropertyValue(ValPtr, ResolvedVal);
			return true;
		}

		if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
		{
			int64 ResolvedVal = Value;
			if (!EnumName.IsEmpty() && ByteProp->Enum)
			{
				const int64 Found = ByteProp->Enum->GetValueByNameString(EnumName);
				if (Found != INDEX_NONE)
				{
					ResolvedVal = Found;
				}
			}
			void* ValPtr = ByteProp->ContainerPtrToValuePtr<void>(Container);
			ByteProp->SetPropertyValue(ValPtr, static_cast<uint8>(ResolvedVal));
			return true;
		}

		return false;
	}
}

FDLSSRuntimeBridge::FDLSSRuntimeBridge()
{
	RefreshLibraryClasses();
}

UClass* FDLSSRuntimeBridge::FindOrLoadLibraryClass(const TCHAR* ShortName, const TCHAR* ScriptPath) const
{
	if (UClass* Found = FindFirstObject<UClass>(ShortName, EFindFirstObjectOptions::ExactClass))
	{
		return Found;
	}
	return StaticLoadClass(UObject::StaticClass(), nullptr, ScriptPath, nullptr, LOAD_Quiet | LOAD_NoWarn);
}

void FDLSSRuntimeBridge::RefreshLibraryClasses()
{
	DLSSLibClass = FindOrLoadLibraryClass(TEXT("DLSSLibrary"), TEXT("/Script/DLSSBlueprint.DLSSLibrary"));
	DLSSGLibClass = FindOrLoadLibraryClass(TEXT("StreamlineLibraryDLSSG"), TEXT("/Script/StreamlineDLSSGBlueprint.StreamlineLibraryDLSSG"));
	ReflexLibClass = FindOrLoadLibraryClass(TEXT("StreamlineLibraryReflex"), TEXT("/Script/StreamlineReflexBlueprint.StreamlineLibraryReflex"));
	DeepDVCLibClass = FindOrLoadLibraryClass(TEXT("StreamlineLibraryDeepDVC"), TEXT("/Script/StreamlineDeepDVCBlueprint.StreamlineLibraryDeepDVC"));
	NISLibClass = FindOrLoadLibraryClass(TEXT("NISLibrary"), TEXT("/Script/NISBlueprint.NISLibrary"));
}

bool FDLSSRuntimeBridge::CallBoolGetter(UClass* LibClass, const TCHAR* FuncName, bool DefaultVal) const
{
	if (!LibClass)
	{
		return DefaultVal;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return DefaultVal;
	}
	FStructOnScope Params(Func);
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
		if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(DLSSBridge_Private::FindReturnProp(Func)))
		{
			return BoolProp->GetPropertyValue_InContainer(Params.GetStructMemory());
		}
	}
	return DefaultVal;
}

void FDLSSRuntimeBridge::CallVoidBoolSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, bool Value) const
{
	if (!LibClass)
	{
		return;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return;
	}
	FStructOnScope Params(Func);
	if (const FBoolProperty* ParamProp = CastField<FBoolProperty>(DLSSBridge_Private::FindInputParam(Func, ParamName)))
	{
		ParamProp->SetPropertyValue_InContainer(Params.GetStructMemory(), Value);
	}
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
	}
}

float FDLSSRuntimeBridge::CallFloatGetter(UClass* LibClass, const TCHAR* FuncName, float DefaultVal) const
{
	if (!LibClass)
	{
		return DefaultVal;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return DefaultVal;
	}
	FStructOnScope Params(Func);
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
		const FProperty* RetProp = DLSSBridge_Private::FindReturnProp(Func);
		if (const FFloatProperty* FloatProp = CastField<FFloatProperty>(RetProp))
		{
			return FloatProp->GetPropertyValue_InContainer(Params.GetStructMemory());
		}
		if (const FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(RetProp))
		{
			return static_cast<float>(DoubleProp->GetPropertyValue_InContainer(Params.GetStructMemory()));
		}
	}
	return DefaultVal;
}

void FDLSSRuntimeBridge::CallVoidFloatSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, float Value) const
{
	if (!LibClass)
	{
		return;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return;
	}
	FStructOnScope Params(Func);
	const FProperty* ParamProp = DLSSBridge_Private::FindInputParam(Func, ParamName);
	if (const FFloatProperty* FloatProp = CastField<FFloatProperty>(ParamProp))
	{
		FloatProp->SetPropertyValue_InContainer(Params.GetStructMemory(), Value);
	}
	else if (const FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(ParamProp))
	{
		DoubleProp->SetPropertyValue_InContainer(Params.GetStructMemory(), static_cast<double>(Value));
	}
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
	}
}

bool FDLSSRuntimeBridge::CallEnumGetter(UClass* LibClass, const TCHAR* FuncName, int64& OutValue, FString& OutEnumName) const
{
	if (!LibClass)
	{
		return false;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return false;
	}
	FStructOnScope Params(Func);
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
		return DLSSBridge_Private::ReadEnumPropValue(DLSSBridge_Private::FindReturnProp(Func), Params.GetStructMemory(), OutValue, OutEnumName);
	}
	return false;
}

void FDLSSRuntimeBridge::CallVoidEnumSetter(UClass* LibClass, const TCHAR* FuncName, const TCHAR* ParamName, int64 Value, const FString& EnumName) const
{
	if (!LibClass)
	{
		return;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return;
	}
	FStructOnScope Params(Func);
	if (const FProperty* ParamProp = DLSSBridge_Private::FindInputParam(Func, ParamName))
	{
		DLSSBridge_Private::WriteEnumPropValue(ParamProp, Params.GetStructMemory(), Value, EnumName);
	}
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
	}
}

bool FDLSSRuntimeBridge::CallEnumArrayGetter(UClass* LibClass, const TCHAR* FuncName, TArray<TPair<int64, FString>>& OutValues) const
{
	OutValues.Reset();
	if (!LibClass)
	{
		return false;
	}
	UFunction* Func = LibClass->FindFunctionByName(FuncName);
	if (!Func)
	{
		return false;
	}
	const FArrayProperty* ArrayProp = CastField<FArrayProperty>(DLSSBridge_Private::FindReturnProp(Func));
	if (!ArrayProp)
	{
		return false;
	}

	FStructOnScope Params(Func);
	if (UObject* CDO = LibClass->GetDefaultObject())
	{
		CDO->ProcessEvent(Func, Params.GetStructMemory());
		FScriptArrayHelper ArrayHelper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Params.GetStructMemory()));
		const int32 Num = ArrayHelper.Num();
		for (int32 Idx = 0; Idx < Num; ++Idx)
		{
			int64 Val = 0;
			FString Name;
			if (const FEnumProperty* InnerEnum = CastField<FEnumProperty>(ArrayProp->Inner))
			{
				const void* ElemPtr = ArrayHelper.GetRawPtr(Idx);
				Val = InnerEnum->GetUnderlyingProperty()->GetSignedIntPropertyValue(ElemPtr);
				if (InnerEnum->GetEnum())
				{
					Name = InnerEnum->GetEnum()->GetNameStringByValue(Val);
				}
				OutValues.Emplace(Val, Name);
			}
			else if (const FByteProperty* InnerByte = CastField<FByteProperty>(ArrayProp->Inner))
			{
				const void* ElemPtr = ArrayHelper.GetRawPtr(Idx);
				Val = static_cast<int64>(InnerByte->GetPropertyValue(ElemPtr));
				if (InnerByte->Enum)
				{
					Name = InnerByte->Enum->GetNameStringByValue(Val);
				}
				OutValues.Emplace(Val, Name);
			}
		}
		return true;
	}
	return false;
}

bool FDLSSRuntimeBridge::CallSupportStatusGetter(UClass* LibClass, const TCHAR* FuncName, FString& OutEnumName) const
{
	int64 DummyVal = 0;
	return CallEnumGetter(LibClass, FuncName, DummyVal, OutEnumName);
}

void FDLSSRuntimeBridge::GetSupportedSRModes(TArray<FDLSSModeOption>& OutOptions) const
{
	OutOptions.Reset();
	TArray<TPair<int64, FString>> RawModes;
	if (CallEnumArrayGetter(DLSSLibClass.Get(), TEXT("GetSupportedDLSSModes"), RawModes) && RawModes.Num() > 0)
	{
		for (const auto& Pair : RawModes)
		{
			FDLSSModeOption Opt;
			Opt.EnumName = Pair.Value;
			Opt.EnumValue = Pair.Key;
			Opt.DisplayName = TranslateSRModeName(Pair.Value);
			OutOptions.Add(MoveTemp(Opt));
		}
	}

	if (!OutOptions.ContainsByPredicate([](const FDLSSModeOption& O) { return O.EnumName == TEXT("Off"); }))
	{
		FDLSSModeOption OffOpt;
		OffOpt.EnumName = TEXT("Off");
		OffOpt.EnumValue = 0;
		OffOpt.DisplayName = TEXT("关闭 (Off)");
		OutOptions.Insert(MoveTemp(OffOpt), 0);
	}
}

void FDLSSRuntimeBridge::GetSupportedFGModes(TArray<FDLSSModeOption>& OutOptions) const
{
	OutOptions.Reset();
	TArray<TPair<int64, FString>> RawModes;
	if (CallEnumArrayGetter(DLSSGLibClass.Get(), TEXT("GetSupportedDLSSGModes"), RawModes) && RawModes.Num() > 0)
	{
		for (const auto& Pair : RawModes)
		{
			FDLSSModeOption Opt;
			Opt.EnumName = Pair.Value;
			Opt.EnumValue = Pair.Key;
			Opt.DisplayName = TranslateFGModeName(Pair.Value);
			OutOptions.Add(MoveTemp(Opt));
		}
	}

	if (!OutOptions.ContainsByPredicate([](const FDLSSModeOption& O) { return O.EnumName == TEXT("Off"); }))
	{
		FDLSSModeOption OffOpt;
		OffOpt.EnumName = TEXT("Off");
		OffOpt.EnumValue = 0;
		OffOpt.DisplayName = TEXT("关闭 (Off)");
		OutOptions.Insert(MoveTemp(OffOpt), 0);
	}
}

void FDLSSRuntimeBridge::GetSupportedReflexModes(TArray<FDLSSModeOption>& OutOptions) const
{
	OutOptions.Reset();
	TArray<TPair<int64, FString>> RawModes;
	if (CallEnumArrayGetter(ReflexLibClass.Get(), TEXT("GetSupportedReflexModes"), RawModes) && RawModes.Num() > 0)
	{
		for (const auto& Pair : RawModes)
		{
			FDLSSModeOption Opt;
			Opt.EnumName = Pair.Value;
			Opt.EnumValue = Pair.Key;
			Opt.DisplayName = TranslateReflexModeName(Pair.Value);
			OutOptions.Add(MoveTemp(Opt));
		}
	}

	if (OutOptions.Num() == 0)
	{
		OutOptions.Add({ TEXT("Off"), TEXT("关闭 (Off)"), 0 });
		OutOptions.Add({ TEXT("Enabled"), TEXT("开启 (Enabled)"), 1 });
		OutOptions.Add({ TEXT("Boost"), TEXT("开启并加速 (Boost)"), 3 });
	}
}

void FDLSSRuntimeBridge::GetSupportedNISModes(TArray<FDLSSModeOption>& OutOptions) const
{
	OutOptions.Reset();
	TArray<TPair<int64, FString>> RawModes;
	if (CallEnumArrayGetter(NISLibClass.Get(), TEXT("GetSupportedNISModes"), RawModes) && RawModes.Num() > 0)
	{
		for (const auto& Pair : RawModes)
		{
			FDLSSModeOption Opt;
			Opt.EnumName = Pair.Value;
			Opt.EnumValue = Pair.Key;
			Opt.DisplayName = TranslateNISModeName(Pair.Value);
			OutOptions.Add(MoveTemp(Opt));
		}
	}

	if (!OutOptions.ContainsByPredicate([](const FDLSSModeOption& O) { return O.EnumName == TEXT("Off"); }))
	{
		OutOptions.Insert({ TEXT("Off"), TEXT("关闭 (Off)"), 0 }, 0);
	}
}

void FDLSSRuntimeBridge::GatherSnapshot(UWorld* World, FDLSSRuntimeSnapshot& OutSnapshot, float InDeltaSeconds)
{
	if (!DLSSLibClass.IsValid() || !DLSSGLibClass.IsValid() || !ReflexLibClass.IsValid())
	{
		RefreshLibraryClasses();
	}

	OutSnapshot = FDLSSRuntimeSnapshot();

	// 1. Frame timing & engine FPS (update smoothed estimator only when a real frame delta is supplied)
	if (InDeltaSeconds > 0.0f)
	{
		const float InstantMs = FMath::Clamp(InDeltaSeconds * 1000.0f, 0.5f, 1000.0f);
		if (SmoothedFPS <= 0.0f)
		{
			SmoothedFrameMs = InstantMs;
			SmoothedFPS = 1000.0f / FMath::Max(InstantMs, 0.1f);
		}
		else
		{
			SmoothedFrameMs = FMath::Lerp(SmoothedFrameMs, InstantMs, 0.35f);
			SmoothedFPS = 1000.0f / FMath::Max(SmoothedFrameMs, 0.1f);
		}
	}
	else if (SmoothedFPS <= 0.0f)
	{
		SmoothedFrameMs = 16.6667f;
		SmoothedFPS = 60.0f;
	}
	OutSnapshot.EngineFPS = SmoothedFPS;
	OutSnapshot.FrameMs = SmoothedFrameMs;

	// 2. Viewport & render resolution
	FVector2D ViewportSize(1920.0f, 1080.0f);
	if (World)
	{
		if (UGameViewportClient* GVC = World->GetGameViewport())
		{
			GVC->GetViewportSize(ViewportSize);
		}
	}
	OutSnapshot.ViewportW = FMath::Max(1, FMath::RoundToInt(ViewportSize.X));
	OutSnapshot.ViewportH = FMath::Max(1, FMath::RoundToInt(ViewportSize.Y));
	OutSnapshot.ScreenPercentage = FMath::Clamp(GetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f), 25.0f, 200.0f);
	OutSnapshot.RenderW = FMath::Max(1, FMath::RoundToInt(OutSnapshot.ViewportW * (OutSnapshot.ScreenPercentage / 100.0f)));
	OutSnapshot.RenderH = FMath::Max(1, FMath::RoundToInt(OutSnapshot.ViewportH * (OutSnapshot.ScreenPercentage / 100.0f)));

	// 3. Plugin presence
	UClass* DLSSCls = DLSSLibClass.Get();
	UClass* DLSSGCls = DLSSGLibClass.Get();
	UClass* ReflexCls = ReflexLibClass.Get();
	UClass* DeepDVCCls = DeepDVCLibClass.Get();
	UClass* NISCls = NISLibClass.Get();

	OutSnapshot.bDLSSPluginPresent = (DLSSCls != nullptr);
	OutSnapshot.bStreamlineDLSSGPresent = (DLSSGCls != nullptr);
	OutSnapshot.bStreamlineReflexPresent = (ReflexCls != nullptr);
	OutSnapshot.bStreamlineDeepDVCPresent = (DeepDVCCls != nullptr);
	OutSnapshot.bNISPluginPresent = (NISCls != nullptr);

	// 4. DLSS-SR / DLSS-RR
	OutSnapshot.bSRSupported = CallBoolGetter(DLSSCls, TEXT("IsDLSSSupported"), false);
	OutSnapshot.bRRSupported = CallBoolGetter(DLSSCls, TEXT("IsDLSSRRSupported"), false);
	OutSnapshot.bHardwareRTSupported = CallBoolGetter(DLSSCls, TEXT("IsRayTracingAvailable"), false);

	FString SRSupportEnum, RRSupportEnum;
	CallSupportStatusGetter(DLSSCls, TEXT("QueryDLSSSupport"), SRSupportEnum);
	CallSupportStatusGetter(DLSSCls, TEXT("QueryDLSSRRSupport"), RRSupportEnum);

	if (DLSSCls && DLSSCls->FindFunctionByName(TEXT("IsDLSSEnabled")))
	{
		OutSnapshot.bSRActive = CallBoolGetter(DLSSCls, TEXT("IsDLSSEnabled"), false);
	}
	else
	{
		OutSnapshot.bSRActive = OutSnapshot.bSRSupported && (GetCVarInt(TEXT("r.NGX.DLSS.Enable"), 0) != 0);
	}

	if (!OutSnapshot.bSRActive)
	{
		OutSnapshot.CurrentSRModeName = TEXT("Off");
		LastSelectedSRModeName = TEXT("Off");
		LastSetSRScreenPct = -1.0f;
	}
	else if (!LastSelectedSRModeName.IsEmpty() && LastSelectedSRModeName != TEXT("Off")
		&& (LastSetSRScreenPct < 0.0f || FMath::IsNearlyEqual(OutSnapshot.ScreenPercentage, LastSetSRScreenPct, 0.8f)))
	{
		OutSnapshot.CurrentSRModeName = LastSelectedSRModeName;
	}
	else if (DLSSCls && !DLSSCls->FindFunctionByName(TEXT("EnableDLSS")))
	{
		int64 SRModeVal = 0;
		if (!CallEnumGetter(DLSSCls, TEXT("GetDLSSMode"), SRModeVal, OutSnapshot.CurrentSRModeName) || OutSnapshot.CurrentSRModeName == TEXT("Off"))
		{
			OutSnapshot.CurrentSRModeName = InferSRModeFromScreenPercentage(OutSnapshot.ScreenPercentage);
		}
		LastSelectedSRModeName = OutSnapshot.CurrentSRModeName;
	}
	else
	{
		OutSnapshot.CurrentSRModeName = InferSRModeFromScreenPercentage(OutSnapshot.ScreenPercentage);
		LastSelectedSRModeName = OutSnapshot.CurrentSRModeName;
		LastSetSRScreenPct = OutSnapshot.ScreenPercentage;
	}

	if (DLSSCls && DLSSCls->FindFunctionByName(TEXT("IsDLSSRREnabled")))
	{
		OutSnapshot.bRRActive = OutSnapshot.bSRActive && CallBoolGetter(DLSSCls, TEXT("IsDLSSRREnabled"), false);
	}
	else
	{
		OutSnapshot.bRRActive = OutSnapshot.bSRActive && (GetCVarInt(TEXT("r.NGX.DLSS.DenoiserMode"), 0) != 0);
	}

	// Hardware RT & VSync
	OutSnapshot.bHardwareRTActive = OutSnapshot.bHardwareRTSupported && (GetCVarInt(TEXT("r.RayTracing"), 0) != 0 || GetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 0) != 0);
	OutSnapshot.bVSyncSupported = DLSSGCls ? CallBoolGetter(DLSSGCls, TEXT("GetDLSSGIsVsyncSupportAvailable"), true) : true;
	OutSnapshot.bVSyncActive = (GetCVarInt(TEXT("r.VSync"), 0) != 0);

	// 5. DLSS-FG / MFG
	OutSnapshot.bFGSupported = CallBoolGetter(DLSSGCls, TEXT("IsDLSSGSupported"), false);
	FString FGSupportEnum;
	CallSupportStatusGetter(DLSSGCls, TEXT("QueryDLSSGSupport"), FGSupportEnum);

	int64 FGModeVal = 0;
	if (!CallEnumGetter(DLSSGCls, TEXT("GetDLSSGMode"), FGModeVal, OutSnapshot.CurrentFGModeName))
	{
		OutSnapshot.CurrentFGModeName = TEXT("Off");
	}
	OutSnapshot.bFGActive = OutSnapshot.bFGSupported && !OutSnapshot.CurrentFGModeName.IsEmpty() && OutSnapshot.CurrentFGModeName != TEXT("Off");

	if (DLSSGCls)
	{
		if (UFunction* FuncTiming = DLSSGCls->FindFunctionByName(TEXT("GetDLSSGFrameTiming")))
		{
			FStructOnScope Params(FuncTiming);
			if (UObject* CDO = DLSSGCls->GetDefaultObject())
			{
				CDO->ProcessEvent(FuncTiming, Params.GetStructMemory());
				if (const FFloatProperty* FPSProp = CastField<FFloatProperty>(FuncTiming->FindPropertyByName(TEXT("FrameRateInHertz"))))
				{
					OutSnapshot.FGOutputFPS = FPSProp->GetPropertyValue_InContainer(Params.GetStructMemory());
				}
				if (const FIntProperty* FramesProp = CastField<FIntProperty>(FuncTiming->FindPropertyByName(TEXT("FramesPresented"))))
				{
					OutSnapshot.FGFramesPresented = FMath::Max(1, FramesProp->GetPropertyValue_InContainer(Params.GetStructMemory()));
				}
			}
		}
	}
	OutSnapshot.bFGActiveAndGenerating = OutSnapshot.bFGActive && (OutSnapshot.FGFramesPresented > 1) && (OutSnapshot.FGOutputFPS > 0.1f);

	// 6. Reflex
	OutSnapshot.bReflexSupported = CallBoolGetter(ReflexCls, TEXT("IsReflexSupported"), false);
	FString ReflexSupportEnum;
	CallSupportStatusGetter(ReflexCls, TEXT("QueryReflexSupport"), ReflexSupportEnum);

	int64 ReflexVal = 0;
	if (!CallEnumGetter(ReflexCls, TEXT("GetReflexMode"), ReflexVal, OutSnapshot.CurrentReflexModeName))
	{
		OutSnapshot.CurrentReflexModeName = TEXT("Off");
	}
	OutSnapshot.bReflexActive = OutSnapshot.bReflexSupported && !OutSnapshot.CurrentReflexModeName.IsEmpty() && OutSnapshot.CurrentReflexModeName != TEXT("Off");
	OutSnapshot.bReflexBoost = OutSnapshot.bReflexActive && OutSnapshot.CurrentReflexModeName.Contains(TEXT("Boost"));
	if (OutSnapshot.bReflexSupported)
	{
		OutSnapshot.ReflexTotalMs = CallFloatGetter(ReflexCls, TEXT("GetGameToRenderLatencyInMs"), 0.0f);
		OutSnapshot.ReflexGameMs = CallFloatGetter(ReflexCls, TEXT("GetGameLatencyInMs"), 0.0f);
		OutSnapshot.ReflexRenderMs = CallFloatGetter(ReflexCls, TEXT("GetRenderLatencyInMs"), 0.0f);
	}
	OutSnapshot.CurrentMaxFPS = FMath::Max(0.0f, GetCVarFloat(TEXT("t.MaxFPS"), 0.0f));

	// 7. NIS
	OutSnapshot.bNISSupported = CallBoolGetter(NISCls, TEXT("IsNISSupported"), DoesCVarExist(TEXT("r.NIS.Enable")));
	const bool bNISEnabled = (GetCVarInt(TEXT("r.NIS.Enable"), 0) != 0);
	const bool bNISUpscale = (GetCVarInt(TEXT("r.NIS.Upscaling"), 0) != 0);
	OutSnapshot.CurrentNISSharpness = FMath::Clamp(GetCVarFloat(TEXT("r.NIS.Sharpness"), 0.0f), 0.0f, 1.0f);
	OutSnapshot.CurrentNISCustomPct = FMath::Clamp(TrackedNISCustomPct, 50.0f, 100.0f);
	OutSnapshot.bNISActive = OutSnapshot.bNISSupported && !OutSnapshot.bSRActive && bNISEnabled && bNISUpscale;
	if (!OutSnapshot.bNISActive)
	{
		OutSnapshot.CurrentNISModeName = TEXT("Off");
		if (OutSnapshot.bSRActive || !bNISUpscale)
		{
			LastSelectedNISModeName = TEXT("Off");
		}
	}
	else if (!LastSelectedNISModeName.IsEmpty() && LastSelectedNISModeName != TEXT("Off"))
	{
		OutSnapshot.CurrentNISModeName = LastSelectedNISModeName;
		if (LastSelectedNISModeName == TEXT("Custom"))
		{
			TrackedNISCustomPct = FMath::Clamp(OutSnapshot.ScreenPercentage, 50.0f, 100.0f);
			OutSnapshot.CurrentNISCustomPct = TrackedNISCustomPct;
		}
	}
	else if (FMath::IsNearlyEqual(OutSnapshot.ScreenPercentage, 77.0f, 0.8f))
	{
		OutSnapshot.CurrentNISModeName = TEXT("UltraQuality");
	}
	else if (FMath::IsNearlyEqual(OutSnapshot.ScreenPercentage, 66.7f, 0.8f))
	{
		OutSnapshot.CurrentNISModeName = TEXT("Quality");
	}
	else if (FMath::IsNearlyEqual(OutSnapshot.ScreenPercentage, 59.0f, 0.8f))
	{
		OutSnapshot.CurrentNISModeName = TEXT("Balanced");
	}
	else if (FMath::IsNearlyEqual(OutSnapshot.ScreenPercentage, 50.0f, 0.8f))
	{
		OutSnapshot.CurrentNISModeName = TEXT("Performance");
	}
	else
	{
		OutSnapshot.CurrentNISModeName = TEXT("Custom");
		TrackedNISCustomPct = FMath::Clamp(OutSnapshot.ScreenPercentage, 50.0f, 100.0f);
		OutSnapshot.CurrentNISCustomPct = TrackedNISCustomPct;
	}

	// 8. DeepDVC
	OutSnapshot.bDeepDVCSupported = CallBoolGetter(DeepDVCCls, TEXT("IsDeepDVCSupported"), false);
	FString DeepDVCSupportEnum;
	CallSupportStatusGetter(DeepDVCCls, TEXT("QueryDeepDVCSupport"), DeepDVCSupportEnum);

	int64 DeepDVCVal = 0;
	if (!CallEnumGetter(DeepDVCCls, TEXT("GetDeepDVCMode"), DeepDVCVal, OutSnapshot.CurrentDeepDVCModeName))
	{
		OutSnapshot.CurrentDeepDVCModeName = TEXT("Off");
	}
	OutSnapshot.bDeepDVCActive = OutSnapshot.bDeepDVCSupported && OutSnapshot.CurrentDeepDVCModeName == TEXT("On");
	if (DeepDVCCls)
	{
		OutSnapshot.CurrentDeepDVCIntensity = FMath::Clamp(CallFloatGetter(DeepDVCCls, TEXT("GetDeepDVCIntensity"), 0.5f), 0.0f, 1.0f);
		OutSnapshot.CurrentDeepDVCSaturation = FMath::Clamp(CallFloatGetter(DeepDVCCls, TEXT("GetDeepDVCSaturationBoost"), 0.5f), 0.0f, 1.0f);
	}

	// 9. Build 8 Badges (order matches 2x4 grid: row1 SR, RR, FG, REFLEX | row2 NIS, DeepDVC, 硬件光追, VSync)
	OutSnapshot.Badges.SetNum(8);

	// 0: DLSS-SR
	OutSnapshot.Badges[0].Label = TEXT("DLSS-SR");
	OutSnapshot.Badges[0].bSupported = OutSnapshot.bSRSupported;
	OutSnapshot.Badges[0].bActive = OutSnapshot.bSRActive;
	OutSnapshot.Badges[0].Tooltip = OutSnapshot.bSRSupported
		? (OutSnapshot.bSRActive ? FString::Printf(TEXT("DLSS-SR 运行中 (%s)"), *TranslateSRModeName(OutSnapshot.CurrentSRModeName)) : TEXT("硬件支持，当前未启用"))
		: TranslateSupportReason(SRSupportEnum, OutSnapshot.bDLSSPluginPresent);

	// 1: DLSS-RR
	OutSnapshot.Badges[1].Label = TEXT("DLSS-RR");
	OutSnapshot.Badges[1].bSupported = OutSnapshot.bRRSupported;
	OutSnapshot.Badges[1].bActive = OutSnapshot.bRRActive;
	OutSnapshot.Badges[1].Tooltip = OutSnapshot.bRRSupported
		? (OutSnapshot.bRRActive ? TEXT("DLSS 光线重建降噪运行中") : TEXT("硬件支持，需先开启 DLSS-SR 后启用"))
		: TranslateSupportReason(RRSupportEnum, OutSnapshot.bDLSSPluginPresent);

	// 2: DLSS-FG
	OutSnapshot.Badges[2].Label = OutSnapshot.bFGActive
		? FString::Printf(TEXT("FG %s"), *FormatShortFGMode(OutSnapshot.CurrentFGModeName))
		: TEXT("DLSS-FG");
	OutSnapshot.Badges[2].bSupported = OutSnapshot.bFGSupported;
	OutSnapshot.Badges[2].bActive = OutSnapshot.bFGActive;
	OutSnapshot.Badges[2].Tooltip = OutSnapshot.bFGSupported
		? (OutSnapshot.bFGActive ? FString::Printf(TEXT("DLSS 帧生成已启用 (%s)"), *TranslateFGModeName(OutSnapshot.CurrentFGModeName)) : TEXT("硬件支持 DLSS 帧生成，当前未开启"))
		: TranslateSupportReason(FGSupportEnum, OutSnapshot.bStreamlineDLSSGPresent);

	// 3: REFLEX
	OutSnapshot.Badges[3].Label = OutSnapshot.bReflexBoost ? TEXT("BOOST") : TEXT("REFLEX");
	OutSnapshot.Badges[3].bSupported = OutSnapshot.bReflexSupported;
	OutSnapshot.Badges[3].bActive = OutSnapshot.bReflexActive;
	OutSnapshot.Badges[3].Tooltip = OutSnapshot.bReflexSupported
		? (OutSnapshot.bReflexActive ? FString::Printf(TEXT("Reflex 低延迟已启用 (%s)"), *TranslateReflexModeName(OutSnapshot.CurrentReflexModeName)) : TEXT("硬件支持 Reflex，当前已关闭"))
		: TranslateSupportReason(ReflexSupportEnum, OutSnapshot.bStreamlineReflexPresent);

	// 4: NIS
	OutSnapshot.Badges[4].Label = TEXT("NIS");
	OutSnapshot.Badges[4].bSupported = OutSnapshot.bNISSupported;
	OutSnapshot.Badges[4].bActive = OutSnapshot.bNISActive;
	OutSnapshot.Badges[4].Tooltip = OutSnapshot.bNISSupported
		? (OutSnapshot.bNISActive ? TEXT("NIS 空间缩放已激活") : (OutSnapshot.bSRActive ? TEXT("支持 NIS（当前开启了互斥的 DLSS-SR）") : TEXT("支持 NIS，当前未开启")))
		: TEXT("未检测到 NIS 插件或当前渲染后端不支持");

	// 5: DeepDVC
	OutSnapshot.Badges[5].Label = TEXT("DeepDVC");
	OutSnapshot.Badges[5].bSupported = OutSnapshot.bDeepDVCSupported;
	OutSnapshot.Badges[5].bActive = OutSnapshot.bDeepDVCActive;
	OutSnapshot.Badges[5].Tooltip = OutSnapshot.bDeepDVCSupported
		? (OutSnapshot.bDeepDVCActive ? TEXT("RTX 动态亮丽增强已启用") : TEXT("硬件支持 DeepDVC，当前未开启"))
		: TranslateSupportReason(DeepDVCSupportEnum, OutSnapshot.bStreamlineDeepDVCPresent);

	// 6: 硬件光追
	OutSnapshot.Badges[6].Label = TEXT("硬件光追");
	OutSnapshot.Badges[6].bSupported = OutSnapshot.bHardwareRTSupported;
	OutSnapshot.Badges[6].bActive = OutSnapshot.bHardwareRTActive;
	OutSnapshot.Badges[6].Tooltip = OutSnapshot.bHardwareRTSupported
		? (OutSnapshot.bHardwareRTActive ? TEXT("显卡及工程硬件光追已启用") : TEXT("硬件支持光追，但项目或当前管线未激活"))
		: TEXT("显卡、驱动或当前 RHI 不支持硬件光追（需 DX12 + SM6 + 光追显卡）");

	// 7: VSync
	OutSnapshot.Badges[7].Label = TEXT("VSync");
	OutSnapshot.Badges[7].bSupported = OutSnapshot.bVSyncSupported;
	OutSnapshot.Badges[7].bActive = OutSnapshot.bVSyncActive;
	OutSnapshot.Badges[7].Tooltip = OutSnapshot.bVSyncSupported
		? (OutSnapshot.bVSyncActive ? TEXT("垂直同步 (r.VSync=1) 已开启") : TEXT("支持 VSync（当前 r.VSync=0 关闭）"))
		: TEXT("当前显示设备或系统设置不支持 DLSS-FG 下开启 VSync");
}

void FDLSSRuntimeBridge::SetSRMode(const FString& EnumName, int64 EnumValue, const FVector2D& ScreenRes)
{
	UClass* DLSSCls = DLSSLibClass.Get();
	const bool bTurnOn = (EnumName != TEXT("Off"));

	if (bTurnOn)
	{
		// Mutually exclusive with NIS spatial upscaling
		if (NISLibClass.IsValid())
		{
			CallVoidEnumSetter(NISLibClass.Get(), TEXT("SetNISMode"), TEXT("NISMode"), 0, TEXT("Off"));
		}
		SetCVarInt(TEXT("r.NIS.Upscaling"), 0);
		LastSelectedNISModeName = TEXT("Off");
	}

	if (DLSSCls && DLSSCls->FindFunctionByName(TEXT("EnableDLSS")))
	{
		CallVoidBoolSetter(DLSSCls, TEXT("EnableDLSS"), TEXT("bEnabled"), bTurnOn);
		if (!bTurnOn)
		{
			CallVoidBoolSetter(DLSSCls, TEXT("EnableDLSSRR"), TEXT("bEnabled"), false);
			SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
			LastSelectedSRModeName = TEXT("Off");
			LastSetSRScreenPct = -1.0f;
			return;
		}
	}
	else if (DLSSCls && DLSSCls->FindFunctionByName(TEXT("SetDLSSMode")))
	{
		// Legacy DLSS plugin fallback (e.g. DLSS 3.7 on older UE without separate EnableDLSS)
		if (UFunction* SetModeFunc = DLSSCls->FindFunctionByName(TEXT("SetDLSSMode")))
		{
			FStructOnScope Params(SetModeFunc);
			if (const FProperty* ModeProp = DLSSBridge_Private::FindInputParam(SetModeFunc, TEXT("DLSSMode")))
			{
				DLSSBridge_Private::WriteEnumPropValue(ModeProp, Params.GetStructMemory(), EnumValue, EnumName);
			}
			if (UObject* CDO = DLSSCls->GetDefaultObject())
			{
				CDO->ProcessEvent(SetModeFunc, Params.GetStructMemory());
			}
		}
	}
	else
	{
		SetCVarInt(TEXT("r.NGX.DLSS.Enable"), bTurnOn ? 1 : 0);
	}

	if (!bTurnOn)
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
		LastSelectedSRModeName = TEXT("Off");
		LastSetSRScreenPct = -1.0f;
		return;
	}

	// Query optimal screen percentage from GetDLSSModeInformation when available
	float TargetScreenPct = 100.0f;
	bool bGotInfo = false;
	if (DLSSCls)
	{
		if (UFunction* InfoFunc = DLSSCls->FindFunctionByName(TEXT("GetDLSSModeInformation")))
		{
			FStructOnScope Params(InfoFunc);
			if (const FProperty* ModeProp = InfoFunc->FindPropertyByName(TEXT("DLSSMode")))
			{
				DLSSBridge_Private::WriteEnumPropValue(ModeProp, Params.GetStructMemory(), EnumValue, EnumName);
			}
			if (const FStructProperty* ResProp = CastField<FStructProperty>(InfoFunc->FindPropertyByName(TEXT("ScreenResolution"))))
			{
				FVector2D SafeRes(FMath::Max(1.0, ScreenRes.X), FMath::Max(1.0, ScreenRes.Y));
				ResProp->CopyCompleteValue(ResProp->ContainerPtrToValuePtr<void>(Params.GetStructMemory()), &SafeRes);
			}
			if (UObject* CDO = DLSSCls->GetDefaultObject())
			{
				CDO->ProcessEvent(InfoFunc, Params.GetStructMemory());
				bool bIsSupp = false;
				if (const FBoolProperty* SuppProp = CastField<FBoolProperty>(InfoFunc->FindPropertyByName(TEXT("bIsSupported"))))
				{
					bIsSupp = SuppProp->GetPropertyValue_InContainer(Params.GetStructMemory());
				}
				if (const FFloatProperty* PctProp = CastField<FFloatProperty>(InfoFunc->FindPropertyByName(TEXT("OptimalScreenPercentage"))))
				{
					const float Opt = PctProp->GetPropertyValue_InContainer(Params.GetStructMemory());
					if (bIsSupp && Opt > 10.0f && Opt <= 100.0f)
					{
						TargetScreenPct = Opt;
						bGotInfo = true;
					}
				}
			}
		}
	}

	if (!bGotInfo)
	{
		if (EnumName == TEXT("DLAA")) TargetScreenPct = 100.0f;
		else if (EnumName == TEXT("UltraQuality")) TargetScreenPct = 77.0f;
		else if (EnumName == TEXT("Quality")) TargetScreenPct = 66.7f;
		else if (EnumName == TEXT("Balanced")) TargetScreenPct = 58.0f;
		else if (EnumName == TEXT("Performance")) TargetScreenPct = 50.0f;
		else if (EnumName == TEXT("UltraPerformance")) TargetScreenPct = 33.3f;
		else TargetScreenPct = 66.7f; // Auto default
	}

	const float AppliedPct = FMath::RoundToFloat(TargetScreenPct);
	SetCVarFloat(TEXT("r.ScreenPercentage"), AppliedPct);
	LastSelectedSRModeName = EnumName;
	LastSetSRScreenPct = AppliedPct;
}

void FDLSSRuntimeBridge::NotifyManualScreenPercentageChanged(float NewScreenPercentage)
{
	if (!LastSelectedSRModeName.IsEmpty() && LastSelectedSRModeName != TEXT("Off"))
	{
		LastSelectedSRModeName = InferSRModeFromScreenPercentage(NewScreenPercentage);
		LastSetSRScreenPct = NewScreenPercentage;
	}
}

void FDLSSRuntimeBridge::SetRREnabled(bool bEnabled)
{
	if (UClass* DLSSCls = DLSSLibClass.Get())
	{
		if (DLSSCls->FindFunctionByName(TEXT("EnableDLSSRR")))
		{
			CallVoidBoolSetter(DLSSCls, TEXT("EnableDLSSRR"), TEXT("bEnabled"), bEnabled);
			return;
		}
	}
	SetCVarInt(TEXT("r.NGX.DLSS.DenoiserMode"), bEnabled ? 1 : 0);
}

void FDLSSRuntimeBridge::SetFGMode(const FString& EnumName, int64 EnumValue)
{
	if (UClass* DLSSGCls = DLSSGLibClass.Get())
	{
		CallVoidEnumSetter(DLSSGCls, TEXT("SetDLSSGMode"), TEXT("DLSSGMode"), EnumValue, EnumName);

		// Enforce NVIDIA architecture requirement: Reflex cannot stay Off when FG is enabled
		if (EnumName != TEXT("Off") && ReflexLibClass.IsValid())
		{
			int64 RVal = 0;
			FString RName;
			if (CallEnumGetter(ReflexLibClass.Get(), TEXT("GetReflexMode"), RVal, RName) && RName == TEXT("Off"))
			{
				CallVoidEnumSetter(ReflexLibClass.Get(), TEXT("SetReflexMode"), TEXT("Mode"), 1, TEXT("Enabled"));
			}
		}
	}
}

void FDLSSRuntimeBridge::SetReflexMode(const FString& EnumName, int64 EnumValue)
{
	if (UClass* ReflexCls = ReflexLibClass.Get())
	{
		CallVoidEnumSetter(ReflexCls, TEXT("SetReflexMode"), TEXT("Mode"), EnumValue, EnumName);
	}
}

void FDLSSRuntimeBridge::SetNISMode(const FString& EnumName, int64 EnumValue)
{
	const bool bTurnOn = (EnumName != TEXT("Off"));
	if (bTurnOn)
	{
		SetCVarInt(TEXT("r.NIS.Enable"), 1);
	}
	if (UClass* NISCls = NISLibClass.Get())
	{
		CallVoidEnumSetter(NISCls, TEXT("SetNISMode"), TEXT("NISMode"), EnumValue, EnumName);
	}
	if (!bTurnOn)
	{
		SetCVarInt(TEXT("r.NIS.Upscaling"), 0);
		SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
		SetCVarInt(TEXT("r.TemporalAA.Upscaler"), 1);
		LastSelectedNISModeName = TEXT("Off");
	}
	else
	{
		LastSelectedNISModeName = EnumName;
	}
}

void FDLSSRuntimeBridge::SetNISSharpness(float Sharpness)
{
	if (Sharpness > 0.0f)
	{
		SetCVarInt(TEXT("r.NIS.Enable"), 1);
	}
	if (UClass* NISCls = NISLibClass.Get())
	{
		CallVoidFloatSetter(NISCls, TEXT("SetNISSharpness"), TEXT("Sharpness"), Sharpness);
	}
	else
	{
		SetCVarFloat(TEXT("r.NIS.Sharpness"), Sharpness);
	}
}

void FDLSSRuntimeBridge::SetNISCustomScreenPercentage(float Percentage)
{
	TrackedNISCustomPct = FMath::Clamp(Percentage, 50.0f, 100.0f);
	if (UClass* NISCls = NISLibClass.Get())
	{
		CallVoidFloatSetter(NISCls, TEXT("SetNISCustomScreenPercentage"), TEXT("CustomScreenPercentage"), TrackedNISCustomPct);
	}
	else
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), TrackedNISCustomPct);
	}
}

void FDLSSRuntimeBridge::SetDeepDVCEnabled(bool bEnabled)
{
	if (UClass* DeepDVCCls = DeepDVCLibClass.Get())
	{
		const FString ModeName = bEnabled ? TEXT("On") : TEXT("Off");
		CallVoidEnumSetter(DeepDVCCls, TEXT("SetDeepDVCMode"), TEXT("DeepDVCMode"), bEnabled ? 1 : 0, ModeName);
	}
}

void FDLSSRuntimeBridge::SetDeepDVCIntensity(float Intensity)
{
	if (UClass* DeepDVCCls = DeepDVCLibClass.Get())
	{
		CallVoidFloatSetter(DeepDVCCls, TEXT("SetDeepDVCIntensity"), TEXT("Intensity"), Intensity);
	}
}

void FDLSSRuntimeBridge::SetDeepDVCSaturationBoost(float Saturation)
{
	if (UClass* DeepDVCCls = DeepDVCLibClass.Get())
	{
		CallVoidFloatSetter(DeepDVCCls, TEXT("SetDeepDVCSaturationBoost"), TEXT("Intensity"), Saturation);
	}
}

bool FDLSSRuntimeBridge::DoesCVarExist(const TCHAR* Name)
{
	return IConsoleManager::Get().FindConsoleVariable(Name) != nullptr;
}

int32 FDLSSRuntimeBridge::GetCVarInt(const TCHAR* Name, int32 DefaultVal)
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		return Var->GetInt();
	}
	return DefaultVal;
}

float FDLSSRuntimeBridge::GetCVarFloat(const TCHAR* Name, float DefaultVal)
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		return Var->GetFloat();
	}
	return DefaultVal;
}

void FDLSSRuntimeBridge::SetCVarInt(const TCHAR* Name, int32 Value)
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		Var->Set(Value, ECVF_SetByConsole);
	}
}

void FDLSSRuntimeBridge::SetCVarFloat(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		Var->Set(Value, ECVF_SetByConsole);
	}
}

void FDLSSRuntimeBridge::ResetAllToDefaults(UWorld* World, const FVector2D& ScreenRes)
{
	// 1. Core features
	SetSRMode(TEXT("Off"), 0, ScreenRes);
	SetRREnabled(false);
	SetFGMode(TEXT("Off"), 0);
	SetCVarInt(TEXT("r.NGX.DLSS.Preset"), 0);
	SetCVarInt(TEXT("r.NGX.DLSSRR.Preset"), 0);

	// 2. Reflex -> Enabled if supported, MaxFPS = 0
	if (CallBoolGetter(ReflexLibClass.Get(), TEXT("IsReflexSupported"), false))
	{
		SetReflexMode(TEXT("Enabled"), 1);
	}
	else
	{
		SetReflexMode(TEXT("Off"), 0);
	}
	SetCVarFloat(TEXT("t.MaxFPS"), 0.0f);

	// 3. NIS
	SetNISMode(TEXT("Off"), 0);
	SetNISSharpness(0.0f);
	TrackedNISCustomPct = 100.0f;
	SetNISCustomScreenPercentage(100.0f);

	// 4. DeepDVC
	SetDeepDVCEnabled(false);
	SetDeepDVCIntensity(0.5f);
	SetDeepDVCSaturationBoost(0.5f);

	// 5. All 18 Advanced CVars (exact defaults from Manual Section 4.1)
	SetCVarInt(TEXT("r.NGX.DLSS.AutoExposure"), 1);
	SetCVarFloat(TEXT("r.NGX.DLSS.ExposureScale"), 1.0f);
	SetCVarInt(TEXT("r.NGX.DLSS.Reflections.TemporalAA"), 1);
	SetCVarInt(TEXT("r.NGX.DLSS.WaterReflections.TemporalAA"), 1);
	SetCVarInt(TEXT("r.NGX.DLSS.EnableAlphaUpscaling"), -1);
	SetCVarInt(TEXT("r.NGX.DLSS.BiasCurrentColorMask"), 0);
	SetCVarInt(TEXT("r.NGX.DLSS.BuiltInDenoiserOverride"), -1);
	SetCVarInt(TEXT("r.NGX.DLSS.GBufferResolve.Compute"), 1);

	SetCVarInt(TEXT("r.Streamline.DLSSG.AdjustMotionBlurTimeScale"), 2);
	SetCVarInt(TEXT("r.Streamline.TagUIColorAlpha"), 1);
	SetCVarInt(TEXT("r.Streamline.DLSSG.FullScreenMenuDetection"), 0);
	SetCVarInt(TEXT("r.Streamline.DLSSG.DynamicResolutionMode"), 0);
	SetCVarInt(TEXT("r.Streamline.DLSSG.RetainResourcesWhenOff"), 0);
	SetCVarInt(TEXT("r.Streamline.DilateMotionVectors"), 0);
	SetCVarInt(TEXT("t.Streamline.Reflex.HandleMaxTickRate"), 1);

	SetCVarInt(TEXT("r.NIS.HDRMode"), -1);
	SetCVarInt(TEXT("r.NIS.HalfPrecision"), -1);
	SetCVarInt(TEXT("r.NIS.Upscaling.AutomaticMipMapLODBias"), 1);

	// Ensure screen percentage is 100
	SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
}

void FDLSSRuntimeBridge::ExecStatCommand(UWorld* World, const TCHAR* Command)
{
	if (!GEngine || !Command)
	{
		return;
	}
	UWorld* TargetWorld = World;
	if (!TargetWorld)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->IsGameWorld())
			{
				TargetWorld = Context.World();
				break;
			}
		}
	}
	if (TargetWorld)
	{
		GEngine->Exec(TargetWorld, Command);
	}
}

FString FDLSSRuntimeBridge::TranslateSupportReason(const FString& SupportEnumName, bool bPluginPresent)
{
	if (!bPluginPresent)
	{
		return TEXT("未检测到对应 NVIDIA 插件（请确认工程已启用 DLSS / Streamline 插件）");
	}
	if (SupportEnumName.IsEmpty())
	{
		return TEXT("当前运行环境不支持该特性");
	}
	if (SupportEnumName.Contains(TEXT("IncompatibleHardware")) || SupportEnumName.Contains(TEXT("Hardware")))
	{
		return TEXT("硬件不支持（DLSS-FG/MFG 需 RTX 40/50 系显卡，DLSS-SR/RR 需 RTX 显卡）");
	}
	if (SupportEnumName.Contains(TEXT("HardwareScheduling")) || SupportEnumName.Contains(TEXT("HAGS")))
	{
		return TEXT("未开启 Windows 硬件加速 GPU 计划 (HAGS)");
	}
	if (SupportEnumName.Contains(TEXT("Driver")))
	{
		return TEXT("NVIDIA 显卡驱动版本过旧，请升级至最新驱动");
	}
	if (SupportEnumName.Contains(TEXT("OperatingSystem")))
	{
		return TEXT("当前 Windows 操作系统版本不满足最低要求");
	}
	if (SupportEnumName.Contains(TEXT("Capture")) || SupportEnumName.Contains(TEXT("Tool")))
	{
		return TEXT("检测到 RenderDoc / 抓帧工具冲突");
	}
	if (SupportEnumName.Contains(TEXT("RHI")) || SupportEnumName.Contains(TEXT("Feature")) || SupportEnumName.Contains(TEXT("NotSupported")))
	{
		return FString::Printf(TEXT("当前渲染环境不支持 (%s，建议确认使用 DX12)"), *SupportEnumName);
	}
	return FString::Printf(TEXT("不可用 (%s)"), *SupportEnumName);
}

FString FDLSSRuntimeBridge::TranslateSRModeName(const FString& EnumName)
{
	if (EnumName == TEXT("Off")) return TEXT("关闭 (Off)");
	if (EnumName == TEXT("Auto")) return TEXT("自动 (Auto)");
	if (EnumName == TEXT("DLAA")) return TEXT("DLAA (原生抗锯齿)");
	if (EnumName == TEXT("UltraQuality")) return TEXT("超级质量 (Ultra Quality)");
	if (EnumName == TEXT("Quality")) return TEXT("质量 (Quality)");
	if (EnumName == TEXT("Balanced")) return TEXT("平衡 (Balanced)");
	if (EnumName == TEXT("Performance")) return TEXT("性能 (Performance)");
	if (EnumName == TEXT("UltraPerformance")) return TEXT("超级性能 (Ultra Perf)");
	return EnumName;
}

FString FDLSSRuntimeBridge::TranslateFGModeName(const FString& EnumName)
{
	if (EnumName == TEXT("Off")) return TEXT("关闭 (Off)");
	if (EnumName == TEXT("Auto")) return TEXT("自动 (Auto)");
	if (EnumName == TEXT("On2X") || EnumName == TEXT("On")) return TEXT("2X (插帧)");
	if (EnumName == TEXT("On3X")) return TEXT("3X (多帧生成)");
	if (EnumName == TEXT("On4X")) return TEXT("4X (多帧生成)");
	if (EnumName == TEXT("On5X")) return TEXT("5X (多帧生成)");
	if (EnumName == TEXT("On6X")) return TEXT("6X (多帧生成)");
	if (EnumName == TEXT("OnDynamic")) return TEXT("动态多帧 (Dynamic)");
	return EnumName;
}

FString FDLSSRuntimeBridge::TranslateReflexModeName(const FString& EnumName)
{
	if (EnumName == TEXT("Off")) return TEXT("关闭 (Off)");
	if (EnumName == TEXT("Enabled")) return TEXT("开启 (Enabled)");
	if (EnumName == TEXT("Boost") || EnumName == TEXT("EnabledPlusBoost")) return TEXT("开启并加速 (Boost)");
	return EnumName;
}

FString FDLSSRuntimeBridge::InferSRModeFromScreenPercentage(float ScreenPct) const
{
	TArray<FDLSSModeOption> Supported;
	GetSupportedSRModes(Supported);
	auto IsSupported = [&Supported](const FString& Name)
	{
		return Supported.ContainsByPredicate([&Name](const FDLSSModeOption& O) { return O.EnumName == Name; });
	};

	struct FCandidate { const TCHAR* Name; float Pct; };
	const FCandidate Candidates[] = {
		{ TEXT("DLAA"), 100.0f },
		{ TEXT("UltraQuality"), 77.0f },
		{ TEXT("Quality"), 66.7f },
		{ TEXT("Balanced"), 58.0f },
		{ TEXT("Performance"), 50.0f },
		{ TEXT("UltraPerformance"), 33.3f },
	};

	FString BestName = TEXT("Quality");
	float BestDiff = FLT_MAX;
	for (const FCandidate& C : Candidates)
	{
		if (IsSupported(C.Name))
		{
			const float Diff = FMath::Abs(ScreenPct - C.Pct);
			if (Diff < BestDiff)
			{
				BestDiff = Diff;
				BestName = C.Name;
			}
		}
	}
	return BestName;
}

FString FDLSSRuntimeBridge::TranslateNISModeName(const FString& EnumName)
{
	if (EnumName == TEXT("Off")) return TEXT("关闭 (Off)");
	if (EnumName == TEXT("UltraQuality")) return TEXT("超级质量 (77%)");
	if (EnumName == TEXT("Quality")) return TEXT("质量 (66.7%)");
	if (EnumName == TEXT("Balanced")) return TEXT("平衡 (59%)");
	if (EnumName == TEXT("Performance")) return TEXT("性能 (50%)");
	if (EnumName == TEXT("Custom")) return TEXT("自定义 (Custom)");
	return EnumName;
}

FString FDLSSRuntimeBridge::FormatShortFGMode(const FString& EnumName)
{
	if (EnumName == TEXT("Auto")) return TEXT("自动");
	if (EnumName == TEXT("OnDynamic")) return TEXT("动态");
	if (EnumName.StartsWith(TEXT("On"))) return EnumName.Mid(2);
	return EnumName;
}
