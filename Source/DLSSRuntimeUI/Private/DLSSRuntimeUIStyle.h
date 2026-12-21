// Copyright ArchVizExplorer. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateTypes.h"

struct FSlateBrush;
struct FSlateFontInfo;

namespace DLSSColors
{
	inline const FLinearColor NvidiaGreen(0.4627f, 0.7255f, 0.0f, 1.0f);        // #76B900
	inline const FLinearColor Cyan(0.0f, 0.7843f, 0.9020f, 1.0f);              // #00C8E6
	inline const FLinearColor Blue(0.2275f, 0.5255f, 1.0f, 1.0f);              // #3A86FF
	inline const FLinearColor Red(0.9020f, 0.2235f, 0.2745f, 1.0f);            // #E63946
	inline const FLinearColor Orange(0.9686f, 0.4980f, 0.0f, 1.0f);            // #F77F00
	inline const FLinearColor KpiOrange(1.0f, 0.5882f, 0.1176f, 1.0f);         // #FF961E
	inline const FLinearColor Purple(0.6078f, 0.3647f, 0.8980f, 1.0f);         // #9B5DE5
	inline const FLinearColor AdvancedGrey(0.6275f, 0.6588f, 0.6902f, 1.0f);   // #A0A8B0

	inline const FLinearColor PanelBg(0.025f, 0.025f, 0.028f, 0.82f);
	inline const FLinearColor HeaderBg(0.015f, 0.015f, 0.018f, 0.90f);
	inline const FLinearColor SectionHeaderBg(0.018f, 0.018f, 0.020f, 0.85f);
	inline const FLinearColor CardBg(0.06f, 0.06f, 0.065f, 0.72f);
	inline const FLinearColor BadgeDarkBar(0.22f, 0.22f, 0.24f, 0.55f);
	inline const FLinearColor NeutralGreyBar(0.42f, 0.43f, 0.46f, 0.85f);
	inline const FLinearColor HairlineWhite(1.0f, 1.0f, 1.0f, 0.12f);

	inline const FLinearColor TextBright(0.96f, 0.96f, 0.97f, 1.0f);
	inline const FLinearColor TextSecondary(0.72f, 0.73f, 0.76f, 1.0f);
	inline const FLinearColor TextMuted(0.48f, 0.49f, 0.52f, 1.0f);
	inline const FLinearColor TextDisabled(0.32f, 0.33f, 0.36f, 0.80f);
}

class FDLSSRuntimeUIStyle
{
public:
	static void Initialize();
	static void Shutdown();
	static FName GetStyleSetName();
	static const ISlateStyle& Get();

	static const FSlateBrush* GetBrush(FName PropertyName);
	static FSlateFontInfo GetFont(int32 Size, bool bBold = false);

	static const FButtonStyle& GetFloatingEntryButtonStyle();
	static const FButtonStyle& GetBorderlessIconButtonStyle();
	static const FButtonStyle& GetSubtleActionButtonStyle();
	static const FComboBoxStyle& GetComboBoxStyle();
	static const FTableRowStyle& GetComboRowStyle();
	static const FSliderStyle& GetSliderStyle();
	static const FScrollBarStyle& GetScrollBarStyle();

private:
	static TSharedPtr<FSlateStyleSet> Create();
	static TSharedPtr<FSlateStyleSet> StyleInstance;

	static FButtonStyle FloatingEntryButtonStyle;
	static FButtonStyle BorderlessIconButtonStyle;
	static FButtonStyle SubtleActionButtonStyle;
	static FComboBoxStyle ComboBoxStyle;
	static FTableRowStyle ComboRowStyle;
	static FSliderStyle SliderStyle;
	static FScrollBarStyle ScrollBarStyle;
};
