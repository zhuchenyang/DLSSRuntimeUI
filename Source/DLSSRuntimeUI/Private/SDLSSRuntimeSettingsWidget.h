// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SComboBox.h"
#include "DLSSRuntimeBridge.h"

class UGameInstance;
class UWorld;
class SBorder;
class SSlider;
class STextBlock;
class SImage;
class SWidget;

struct FDLSSComboItem
{
	FString DisplayText;
	FString EnumName;
	int64 EnumValue = 0;
	int32 IntValue = 0;
};

/**
 * Pure-Slate frosted-glass DLSS Runtime Settings floating toggle + drawer widget.
 */
class SDLSSRuntimeSettingsWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDLSSRuntimeSettingsWidget)
		: _WorldProvider(nullptr)
		, _InitialExpanded(false)
		, _InitialStatusBarOpen(true)
	{}
		SLATE_ARGUMENT(UGameInstance*, WorldProvider)
		SLATE_ARGUMENT(bool, InitialExpanded)
		SLATE_ARGUMENT(bool, InitialStatusBarOpen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

	void SetDrawerExpanded(bool bExpand);
	void ToggleDrawerExpanded();
	bool IsDrawerExpanded() const { return bIsExpanded; }

private:
	using FComboItemPtr = TSharedPtr<FDLSSComboItem>;

	// UI builders
	TSharedRef<SWidget> BuildFloatingEntryButton();
	TSharedRef<SWidget> BuildMainDrawer();
	TSharedRef<SWidget> BuildMainHeader();
	TSharedRef<SWidget> BuildStatusMonitorSection();
	TSharedRef<SWidget> BuildCoreSections();
	TSharedRef<SWidget> BuildAdvancedSection();

	TSharedRef<SWidget> BuildCollapsibleSection(
		const FLinearColor& BarColor,
		FName IconBrushName,
		const FString& Title,
		bool* OpenFlagPtr,
		const TSharedRef<SWidget>& BodyWidget,
		TFunction<void(bool)> OnToggledFn = nullptr);
	TSharedRef<SWidget> BuildAdvancedSubGroup(
		const FLinearColor& BarColor,
		const FString& SubTitle,
		bool* OpenFlagPtr,
		const TSharedRef<SWidget>& BodyWidget);
	TSharedRef<SWidget> BuildLabeledRow(const FString& Label, const TSharedRef<SWidget>& ControlWidget, const FString& Tooltip = FString());
	TSharedRef<SWidget> BuildIconToggleControl(
		TAttribute<bool> IsCheckedAttr,
		TAttribute<bool> IsEnabledAttr,
		TFunction<void()> OnClickedFn,
		const FString& Tooltip = FString());
	TSharedRef<SWidget> BuildSliderWithReadout(
		float MinVal,
		float MaxVal,
		float StepSize,
		TAttribute<float> ValueAttr,
		TAttribute<bool> IsEnabledAttr,
		TFunction<void(float)> OnChangedFn,
		TFunction<FText(float)> FormatTextFn);
	TSharedRef<SWidget> BuildComboControl(
		TSharedPtr<SComboBox<FComboItemPtr>>& OutCombo,
		TArray<FComboItemPtr>& ItemsSource,
		TAttribute<FText> CurrentTextAttr,
		TAttribute<bool> IsEnabledAttr,
		TFunction<void(FComboItemPtr)> OnSelectedFn);

	TSharedRef<SWidget> BuildCVarIntToggleRow(const FString& Label, const TCHAR* CVarName, const FString& Tooltip = FString());
	TSharedRef<SWidget> BuildCVarIntComboRow(
		const FString& Label,
		const TCHAR* CVarName,
		const TArray<TPair<int32, FString>>& Choices,
		const FString& Tooltip = FString());
	TSharedRef<SWidget> BuildCVarFloatSliderRow(
		const FString& Label,
		const TCHAR* CVarName,
		float MinVal,
		float MaxVal,
		float StepSize,
		const FString& Tooltip = FString());

	// Sync & telemetry
	void RefreshTelemetryAndControls(float DeltaTimeForFPS);
	void RebuildDynamicComboOptions();
	uint32 ComputePluginPresenceMask() const;
	UWorld* ResolveWorld() const;
	FVector2D GetViewportScreenRes() const;

	// State helpers
	static FText FormatNumberWithCommas(int32 Value);

private:
	TWeakObjectPtr<UGameInstance> WorldProvider;
	FDLSSRuntimeBridge Bridge;
	FDLSSRuntimeSnapshot Snapshot;

	bool bIsExpanded = false;
	bool bStatusBarOpen = true;
	bool bSROpen = false;
	bool bRROpen = false;
	bool bFGOpen = false;
	bool bReflexOpen = false;
	bool bNISOpen = false;
	bool bDeepDVCOpen = false;
	bool bAdvancedOpen = false;
	bool bAdvSROpen = true;
	bool bAdvRROpen = true;
	bool bAdvFGReflexOpen = true;
	bool bAdvNISOpen = true;
	bool bIsSyncingUI = false;
	bool bIsDraggingSlider = false;
	double LastRefreshTime = -1.0;
	float FrameTimeAccum = 0.0f;
	int32 FrameCountAccum = 0;
	uint32 LastPluginPresenceMask = 0;

	// Drawer container
	TSharedPtr<SWidget> DrawerWrapper;
	TSharedPtr<SWidget> StatusMonitorBody;

	// Entry button accent bar
	TSharedPtr<SBorder> EntryAccentBar;

	// Status KPI text blocks
	TSharedPtr<STextBlock> KpiFpsPrimaryText;
	TSharedPtr<STextBlock> KpiFpsSecondaryText;
	TSharedPtr<STextBlock> KpiResPrimaryText;
	TSharedPtr<STextBlock> KpiResSecondaryText;
	TSharedPtr<STextBlock> KpiReflexPrimaryText;
	TSharedPtr<STextBlock> KpiReflexSecondaryText;

	// 8 Badges
	struct FBadgeWidgets
	{
		TSharedPtr<SBorder> RootContainer;
		TSharedPtr<SBorder> AccentBar;
		TSharedPtr<STextBlock> LabelText;
	};
	TArray<FBadgeWidgets> BadgeWidgets;

	// Core ComboBoxes & Option Lists
	TArray<FComboItemPtr> SRModeItems;
	TArray<FComboItemPtr> SRPresetItems;
	TArray<FComboItemPtr> RRModePresetItems;
	TArray<FComboItemPtr> FGModeItems;
	TArray<FComboItemPtr> ReflexModeItems;
	TArray<FComboItemPtr> NISModeItems;

	TSharedPtr<SComboBox<FComboItemPtr>> SRModeCombo;
	TSharedPtr<SComboBox<FComboItemPtr>> SRPresetCombo;
	TSharedPtr<SComboBox<FComboItemPtr>> RRPresetCombo;
	TSharedPtr<SComboBox<FComboItemPtr>> FGModeCombo;
	TSharedPtr<SComboBox<FComboItemPtr>> ReflexModeCombo;
	TSharedPtr<SComboBox<FComboItemPtr>> NISModeCombo;

	FString SelectedSRModeText;
	FString SelectedSRPresetText;
	FString SelectedRRPresetText;
	FString SelectedFGModeText;
	FString SelectedReflexModeText;
	FString SelectedNISModeText;

	// Cached slider values
	float CachedScreenPct = 100.0f;
	float CachedMaxFPS = 0.0f;
	float CachedNISSharpness = 0.0f;
	float CachedNISCustomPct = 100.0f;
	float CachedDeepDVCIntensity = 0.5f;
	float CachedDeepDVCSaturation = 0.5f;

	// Cached advanced CVar values
	TMap<FString, int32> CachedCVarInts;
	TMap<FString, float> CachedCVarFloats;
	TArray<TFunction<void()>> AdvancedSyncCallbacks;
};
