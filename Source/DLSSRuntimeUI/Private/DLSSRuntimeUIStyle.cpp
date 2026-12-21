// Copyright ArchVizExplorer. All Rights Reserved.

#include "DLSSRuntimeUIStyle.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyleRegistry.h"

TSharedPtr<FSlateStyleSet> FDLSSRuntimeUIStyle::StyleInstance = nullptr;
FButtonStyle FDLSSRuntimeUIStyle::FloatingEntryButtonStyle;
FButtonStyle FDLSSRuntimeUIStyle::BorderlessIconButtonStyle;
FButtonStyle FDLSSRuntimeUIStyle::SubtleActionButtonStyle;
FComboBoxStyle FDLSSRuntimeUIStyle::ComboBoxStyle;
FTableRowStyle FDLSSRuntimeUIStyle::ComboRowStyle;
FSliderStyle FDLSSRuntimeUIStyle::SliderStyle;
FScrollBarStyle FDLSSRuntimeUIStyle::ScrollBarStyle;

FName FDLSSRuntimeUIStyle::GetStyleSetName()
{
	static FName StyleSetName(TEXT("DLSSRuntimeUIStyle"));
	return StyleSetName;
}

void FDLSSRuntimeUIStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FDLSSRuntimeUIStyle::Shutdown()
{
	if (StyleInstance.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
		ensure(StyleInstance.IsUnique());
		StyleInstance.Reset();
	}
}

const ISlateStyle& FDLSSRuntimeUIStyle::Get()
{
	return *StyleInstance;
}

const FSlateBrush* FDLSSRuntimeUIStyle::GetBrush(FName PropertyName)
{
	if (StyleInstance.IsValid())
	{
		return StyleInstance->GetBrush(PropertyName);
	}
	return FCoreStyle::Get().GetDefaultBrush();
}

FSlateFontInfo FDLSSRuntimeUIStyle::GetFont(int32 Size, bool bBold)
{
	return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
}

TSharedPtr<FSlateStyleSet> FDLSSRuntimeUIStyle::Create()
{
	TSharedPtr<FSlateStyleSet> Style = MakeShareable(new FSlateStyleSet(GetStyleSetName()));

	FString IconsDir;
	if (TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("DLSSRuntimeUI")))
	{
		IconsDir = FPaths::Combine(Plugin->GetBaseDir(), TEXT("Resources"), TEXT("Icons"));
	}
	else
	{
		IconsDir = FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("DLSSRuntimeUI"), TEXT("Resources"), TEXT("Icons"));
	}

	auto RegIcon = [&Style, &IconsDir](const TCHAR* BrushName, const TCHAR* FileName, const FVector2D& Size)
	{
		const FString FullPath = FPaths::Combine(IconsDir, FileName);
		Style->Set(BrushName, new FSlateImageBrush(FullPath, Size));
	};

	RegIcon(TEXT("DLSS.Icon.NvidiaLogo"), TEXT("Icon_NVIDIA_Logo.png"), FVector2D(26.0f, 26.0f));
	RegIcon(TEXT("DLSS.Icon.NvidiaSmall"), TEXT("Icon_NVIDIA_Logo.png"), FVector2D(20.0f, 20.0f));
	RegIcon(TEXT("DLSS.Icon.Reset"), TEXT("Icon_Reset.png"), FVector2D(16.0f, 16.0f));
	RegIcon(TEXT("DLSS.Icon.Close"), TEXT("Icon_Close.png"), FVector2D(16.0f, 16.0f));
	RegIcon(TEXT("DLSS.Icon.CheckBoxOn"), TEXT("Icon_CheckBox_On.png"), FVector2D(20.0f, 20.0f));
	RegIcon(TEXT("DLSS.Icon.CheckBoxOff"), TEXT("Icon_CheckBox_Off.png"), FVector2D(20.0f, 20.0f));
	RegIcon(TEXT("DLSS.Icon.SR"), TEXT("Icon_DLSS_SR.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.RR"), TEXT("Icon_DLSS_RR.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.FG"), TEXT("Icon_DLSS_FG.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.Reflex"), TEXT("Icon_DLSS_Reflex.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.NIS"), TEXT("Icon_DLSS_NIS.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.DeepDVC"), TEXT("Icon_DLSS_DeepDVC.png"), FVector2D(18.0f, 18.0f));
	RegIcon(TEXT("DLSS.Icon.Advanced"), TEXT("Icon_DLSS_Advanced.png"), FVector2D(18.0f, 18.0f));

	// White solid brush (tinted dynamically via BorderBackgroundColor / ColorAndOpacity)
	Style->Set(TEXT("DLSS.Brush.White"), new FSlateColorBrush(FLinearColor::White));
	Style->Set(TEXT("DLSS.Brush.Transparent"), new FSlateColorBrush(FLinearColor::Transparent));
	Style->Set(TEXT("DLSS.Brush.PanelBg"), new FSlateColorBrush(DLSSColors::PanelBg));
	Style->Set(TEXT("DLSS.Brush.HeaderBg"), new FSlateColorBrush(DLSSColors::HeaderBg));
	Style->Set(TEXT("DLSS.Brush.SectionHeaderBg"), new FSlateColorBrush(DLSSColors::SectionHeaderBg));
	Style->Set(TEXT("DLSS.Brush.CardBg"), new FSlateColorBrush(DLSSColors::CardBg));
	Style->Set(TEXT("DLSS.Brush.Hairline"), new FSlateColorBrush(DLSSColors::HairlineWhite));

	// Floating entry button (matches dark monochrome ArchViz toolbar)
	FloatingEntryButtonStyle = FButtonStyle()
		.SetNormal(FSlateColorBrush(FLinearColor(0.06f, 0.06f, 0.07f, 0.88f)))
		.SetHovered(FSlateColorBrush(FLinearColor(0.11f, 0.11f, 0.12f, 0.94f)))
		.SetPressed(FSlateColorBrush(FLinearColor(0.16f, 0.16f, 0.18f, 0.98f)))
		.SetDisabled(FSlateColorBrush(FLinearColor(0.04f, 0.04f, 0.04f, 0.50f)))
		.SetNormalPadding(FMargin(0.0f))
		.SetPressedPadding(FMargin(0.0f));

	// Borderless icon buttons (Reset / Close / Checkbox toggle)
	BorderlessIconButtonStyle = FButtonStyle()
		.SetNormal(FSlateColorBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f)))
		.SetHovered(FSlateColorBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.12f)))
		.SetPressed(FSlateColorBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.22f)))
		.SetDisabled(FSlateColorBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f)))
		.SetNormalPadding(FMargin(0.0f))
		.SetPressedPadding(FMargin(0.0f));

	// Subtle action buttons (Stat DLSS / Stat DLSSG / Stat FPS)
	SubtleActionButtonStyle = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.08f, 0.09f, 0.85f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.18f), 1.0f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.15f, 0.15f, 0.17f, 0.95f), 2.0f, FLinearColor(0.4627f, 0.7255f, 0.0f, 0.75f), 1.0f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.20f, 0.20f, 0.22f, 1.0f), 2.0f, DLSSColors::NvidiaGreen, 1.0f))
		.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.04f, 0.05f, 0.45f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.06f), 1.0f))
		.SetNormalPadding(FMargin(8.0f, 4.0f))
		.SetPressedPadding(FMargin(8.0f, 5.0f, 8.0f, 3.0f));

	// ComboBox style (minimal outlined dark glass)
	const FComboButtonStyle DefaultComboBtn = FCoreStyle::Get().GetWidgetStyle<FComboBoxStyle>("ComboBox").ComboButtonStyle;
	FButtonStyle ComboBtn = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.05f, 0.06f, 0.88f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.22f), 1.0f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.10f, 0.10f, 0.12f, 0.95f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.40f), 1.0f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.14f, 0.14f, 0.16f, 1.0f), 2.0f, DLSSColors::NvidiaGreen, 1.0f))
		.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.04f, 0.04f, 0.45f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.07f), 1.0f))
		.SetNormalPadding(FMargin(8.0f, 4.0f))
		.SetPressedPadding(FMargin(8.0f, 4.0f));

	FComboButtonStyle CustomComboBtn = DefaultComboBtn;
	CustomComboBtn.SetButtonStyle(ComboBtn);
	CustomComboBtn.SetMenuBorderBrush(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.04f, 0.05f, 0.98f), 2.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.20f), 1.0f));
	CustomComboBtn.SetMenuBorderPadding(FMargin(2.0f));

	ComboBoxStyle = FCoreStyle::Get().GetWidgetStyle<FComboBoxStyle>("ComboBox");
	ComboBoxStyle.SetComboButtonStyle(CustomComboBtn);
	ComboBoxStyle.SetContentPadding(FMargin(4.0f, 2.0f));

	ComboRowStyle = FCoreStyle::Get().GetWidgetStyle<FTableRowStyle>("ComboBox.Row");
	ComboRowStyle.SetEvenRowBackgroundBrush(FSlateColorBrush(FLinearColor(0.04f, 0.04f, 0.05f, 0.95f)));
	ComboRowStyle.SetOddRowBackgroundBrush(FSlateColorBrush(FLinearColor(0.05f, 0.05f, 0.06f, 0.95f)));
	ComboRowStyle.SetEvenRowBackgroundHoveredBrush(FSlateColorBrush(FLinearColor(0.18f, 0.18f, 0.20f, 0.95f)));
	ComboRowStyle.SetOddRowBackgroundHoveredBrush(FSlateColorBrush(FLinearColor(0.18f, 0.18f, 0.20f, 0.95f)));
	ComboRowStyle.SetActiveBrush(FSlateColorBrush(FLinearColor(0.4627f, 0.7255f, 0.0f, 0.35f)));
	ComboRowStyle.SetActiveHoveredBrush(FSlateColorBrush(FLinearColor(0.4627f, 0.7255f, 0.0f, 0.50f)));
	ComboRowStyle.SetInactiveBrush(FSlateColorBrush(FLinearColor(0.25f, 0.25f, 0.28f, 0.65f)));
	ComboRowStyle.SetInactiveHoveredBrush(FSlateColorBrush(FLinearColor(0.30f, 0.30f, 0.33f, 0.75f)));
	ComboRowStyle.SetTextColor(DLSSColors::TextBright);
	ComboRowStyle.SetSelectedTextColor(FLinearColor::White);

	// Slider style
	SliderStyle = FSliderStyle()
		.SetNormalBarImage(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.18f), 1.5f))
		.SetHoveredBarImage(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.30f), 1.5f))
		.SetDisabledBarImage(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.07f), 1.5f))
		.SetNormalThumbImage(FSlateRoundedBoxBrush(FLinearColor(0.95f, 0.95f, 0.97f, 1.0f), 6.0f, FVector2D(12.0f, 12.0f)))
		.SetHoveredThumbImage(FSlateRoundedBoxBrush(DLSSColors::NvidiaGreen, 6.0f, FVector2D(13.0f, 13.0f)))
		.SetDisabledThumbImage(FSlateRoundedBoxBrush(FLinearColor(0.35f, 0.35f, 0.38f, 0.70f), 6.0f, FVector2D(12.0f, 12.0f)))
		.SetBarThickness(3.0f);

	// Slim scrollbar style
	ScrollBarStyle = FCoreStyle::Get().GetWidgetStyle<FScrollBarStyle>("ScrollBar");
	ScrollBarStyle.SetNormalThumbImage(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.25f), 2.0f));
	ScrollBarStyle.SetHoveredThumbImage(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.45f), 2.0f));
	ScrollBarStyle.SetDraggedThumbImage(FSlateRoundedBoxBrush(DLSSColors::NvidiaGreen, 2.0f));
	ScrollBarStyle.SetThickness(4.0f);

	return Style;
}

const FButtonStyle& FDLSSRuntimeUIStyle::GetFloatingEntryButtonStyle()
{
	return FloatingEntryButtonStyle;
}

const FButtonStyle& FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle()
{
	return BorderlessIconButtonStyle;
}

const FButtonStyle& FDLSSRuntimeUIStyle::GetSubtleActionButtonStyle()
{
	return SubtleActionButtonStyle;
}

const FComboBoxStyle& FDLSSRuntimeUIStyle::GetComboBoxStyle()
{
	return ComboBoxStyle;
}

const FTableRowStyle& FDLSSRuntimeUIStyle::GetComboRowStyle()
{
	return ComboRowStyle;
}

const FSliderStyle& FDLSSRuntimeUIStyle::GetSliderStyle()
{
	return SliderStyle;
}

const FScrollBarStyle& FDLSSRuntimeUIStyle::GetScrollBarStyle()
{
	return ScrollBarStyle;
}
