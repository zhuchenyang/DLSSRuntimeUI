// Copyright ArchVizExplorer. All Rights Reserved.

#include "SDLSSRuntimeSettingsWidget.h"
#include "DLSSRuntimeUIStyle.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace DLSSWidget_Private
{
	const float DrawerWidth = 460.0f;
	const float DrawerMaxHeight = 760.0f;
	const float ControlColumnWidth = 216.0f;
}

void SDLSSRuntimeSettingsWidget::Construct(const FArguments& InArgs)
{
	WorldProvider = InArgs._WorldProvider;
	bIsExpanded = InArgs._InitialExpanded;
	bStatusBarOpen = InArgs._InitialStatusBarOpen;
	bAdvancedOpen = false;

	RebuildDynamicComboOptions();

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Right)
		[
			BuildFloatingEntryButton()
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Right)
		.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
		[
			SAssignNew(DrawerWrapper, SBox)
			.Visibility_Lambda([this]() { return bIsExpanded ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildMainDrawer()
			]
		]
	];

	RefreshTelemetryAndControls(-1.0f);
	LastPluginPresenceMask = ComputePluginPresenceMask();
}

void SDLSSRuntimeSettingsWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	if (!bIsExpanded)
	{
		return;
	}

	if (InDeltaTime > 0.0f)
	{
		FrameTimeAccum += InDeltaTime;
		FrameCountAccum += 1;
	}

	if (LastRefreshTime < 0.0 || (InCurrentTime - LastRefreshTime) >= 0.1)
	{
		LastRefreshTime = InCurrentTime;
		const float AvgDelta = (FrameCountAccum > 0) ? (FrameTimeAccum / static_cast<float>(FrameCountAccum)) : InDeltaTime;
		FrameTimeAccum = 0.0f;
		FrameCountAccum = 0;
		RefreshTelemetryAndControls(AvgDelta);
	}
}

FReply SDLSSRuntimeSettingsWidget::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled();
}

FReply SDLSSRuntimeSettingsWidget::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled();
}

FReply SDLSSRuntimeSettingsWidget::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled();
}

void SDLSSRuntimeSettingsWidget::SetDrawerExpanded(bool bExpand)
{
	bIsExpanded = bExpand;
	if (bIsExpanded)
	{
		LastRefreshTime = -1.0;
		FrameTimeAccum = 0.0f;
		FrameCountAccum = 0;
		RefreshTelemetryAndControls(-1.0f);
	}
}

void SDLSSRuntimeSettingsWidget::ToggleDrawerExpanded()
{
	SetDrawerExpanded(!bIsExpanded);
}

UWorld* SDLSSRuntimeSettingsWidget::ResolveWorld() const
{
	if (UGameInstance* GI = WorldProvider.Get())
	{
		if (UWorld* W = GI->GetWorld())
		{
			return W;
		}
	}
	if (GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->IsGameWorld())
			{
				return Context.World();
			}
		}
	}
	return nullptr;
}

FVector2D SDLSSRuntimeSettingsWidget::GetViewportScreenRes() const
{
	if (UWorld* W = ResolveWorld())
	{
		if (UGameViewportClient* GVC = W->GetGameViewport())
		{
			FVector2D OutSize;
			GVC->GetViewportSize(OutSize);
			if (OutSize.X > 1.0f && OutSize.Y > 1.0f)
			{
				return OutSize;
			}
		}
	}
	return FVector2D(1920.0f, 1080.0f);
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildFloatingEntryButton()
{
	return SNew(SBox)
		.HeightOverride(34.0f)
		[
			SNew(SBorder)
			.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.Hairline")))
			.Padding(FMargin(1.0f))
			[
				SNew(SButton)
				.ButtonStyle(&FDLSSRuntimeUIStyle::GetFloatingEntryButtonStyle())
				.ClickMethod(EButtonClickMethod::MouseDown)
				.IsFocusable(false)
				.ContentPadding(FMargin(0.0f))
				.OnClicked_Lambda([this]() -> FReply
				{
					ToggleDrawerExpanded();
					return FReply::Handled();
				})
				[
					SNew(SHorizontalBox)
					// 3px accent bar: NVIDIA green when open, neutral grey when closed
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SBox)
						.WidthOverride(3.0f)
						[
							SAssignNew(EntryAccentBar, SBorder)
							.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
							.BorderBackgroundColor_Lambda([this]() -> FSlateColor
							{
								return bIsExpanded ? DLSSColors::NvidiaGreen : DLSSColors::NeutralGreyBar;
							})
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(10.0f, 0.0f, 7.0f, 0.0f))
					[
						SNew(SImage)
						.Image(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.NvidiaSmall")))
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("DLSS 设置")))
						.Font(FDLSSRuntimeUIStyle::GetFont(11, true))
						.ColorAndOpacity(DLSSColors::TextBright)
					]
				]
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildMainDrawer()
{
	return SNew(SBox)
		.WidthOverride(DLSSWidget_Private::DrawerWidth)
		.MaxDesiredHeight(DLSSWidget_Private::DrawerMaxHeight)
		[
			SNew(SBorder)
			.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.Hairline")))
			.Padding(FMargin(1.0f))
			[
				SNew(SBackgroundBlur)
				.BlurStrength(20.0f)
				.BlurRadius(12)
				[
					SNew(SBorder)
					.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.PanelBg")))
					.Padding(FMargin(0.0f))
					[
						SNew(SVerticalBox)
						// 1. Main Header
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							BuildMainHeader()
						]
						// Subtle bottom divider under header
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(SBox)
							.HeightOverride(1.0f)
							[
								SNew(SBorder)
								.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.Hairline")))
							]
						]
						// 2. Pinned Real-Time Status Monitor (stays fixed above scrollbox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(12.0f, 10.0f, 12.0f, 8.0f))
						[
							BuildStatusMonitorSection()
						]
						// Divider between Status Monitor and ScrollBox
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(SBox)
							.HeightOverride(1.0f)
							[
								SNew(SBorder)
								.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.Hairline")))
							]
						]
						// 3. Scrollable Body (6 Core Sections + Advanced CVars)
						+ SVerticalBox::Slot()
						.FillHeight(1.0f)
						[
							SNew(SScrollBox)
							.ScrollBarStyle(&FDLSSRuntimeUIStyle::GetScrollBarStyle())
							.ScrollBarAlwaysVisible(false)
							+ SScrollBox::Slot()
							.Padding(FMargin(12.0f, 8.0f, 12.0f, 8.0f))
							[
								BuildCoreSections()
							]
							+ SScrollBox::Slot()
							.Padding(FMargin(12.0f, 2.0f, 12.0f, 12.0f))
							[
								BuildAdvancedSection()
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildMainHeader()
{
	return SNew(SBox)
		.HeightOverride(44.0f)
		[
			SNew(SBorder)
			.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.HeaderBg")))
			.Padding(FMargin(0.0f))
			[
				SNew(SHorizontalBox)
				// 5px flush-left NVIDIA green accent bar
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SBox)
					.WidthOverride(5.0f)
					[
						SNew(SBorder)
						.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
						.BorderBackgroundColor(DLSSColors::NvidiaGreen)
					]
				]
				// NVIDIA eye mark (26x26)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(12.0f, 0.0f, 10.0f, 0.0f))
				[
					SNew(SImage)
					.Image(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.NvidiaLogo")))
					.ColorAndOpacity(FLinearColor::White)
				]
				// Title
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("NVIDIA DLSS 运行时设置")))
					.Font(FDLSSRuntimeUIStyle::GetFont(13, true))
					.ColorAndOpacity(DLSSColors::TextBright)
				]
				// Reset Icon Button (borderless 28x28)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(4.0f, 0.0f, 2.0f, 0.0f))
				[
					SNew(SBox)
					.WidthOverride(28.0f)
					.HeightOverride(28.0f)
					[
						SNew(SButton)
						.ButtonStyle(&FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle())
						.ClickMethod(EButtonClickMethod::MouseDown)
						.IsFocusable(false)
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						.ToolTipText(FText::FromString(TEXT("恢复全部核心参数与高级 CVar 至默认状态")))
						.OnClicked_Lambda([this]() -> FReply
						{
							Bridge.ResetAllToDefaults(ResolveWorld(), GetViewportScreenRes());
							RefreshTelemetryAndControls(-1.0f);
							return FReply::Handled();
						})
						[
							SNew(SImage)
							.Image(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.Reset")))
							.ColorAndOpacity(DLSSColors::TextBright)
						]
					]
				]
				// Close Icon Button (borderless 28x28)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(2.0f, 0.0f, 10.0f, 0.0f))
				[
					SNew(SBox)
					.WidthOverride(28.0f)
					.HeightOverride(28.0f)
					[
						SNew(SButton)
						.ButtonStyle(&FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle())
						.ClickMethod(EButtonClickMethod::MouseDown)
						.IsFocusable(false)
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						.ToolTipText(FText::FromString(TEXT("收起 DLSS 运行时设置面板")))
						.OnClicked_Lambda([this]() -> FReply
						{
							SetDrawerExpanded(false);
							return FReply::Handled();
						})
						[
							SNew(SImage)
							.Image(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.Close")))
							.ColorAndOpacity(DLSSColors::TextBright)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildStatusMonitorSection()
{
	BadgeWidgets.SetNum(8);

	auto BuildKpiCard = [](const FLinearColor& BarColor, const FString& Title, TSharedPtr<STextBlock>& OutPrimary, TSharedPtr<STextBlock>& OutSecondary) -> TSharedRef<SWidget>
	{
		return SNew(SBorder)
			.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.CardBg")))
			.Padding(FMargin(0.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SBox)
					.WidthOverride(3.0f)
					[
						SNew(SBorder)
						.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
						.BorderBackgroundColor(BarColor)
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(FMargin(8.0f, 6.0f, 6.0f, 6.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(Title))
						.Font(FDLSSRuntimeUIStyle::GetFont(8, false))
						.ColorAndOpacity(DLSSColors::TextSecondary)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 2.0f, 0.0f, 1.0f))
					[
						SAssignNew(OutPrimary, STextBlock)
						.Text(FText::FromString(TEXT("--")))
						.Font(FDLSSRuntimeUIStyle::GetFont(12, true))
						.ColorAndOpacity(DLSSColors::TextBright)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(OutSecondary, STextBlock)
						.Text(FText::FromString(TEXT("--")))
						.Font(FDLSSRuntimeUIStyle::GetFont(8, false))
						.ColorAndOpacity(DLSSColors::TextMuted)
					]
				]
			];
	};

	TSharedRef<SUniformGridPanel> BadgeGrid = SNew(SUniformGridPanel)
		.SlotPadding(FMargin(2.5f));

	for (int32 i = 0; i < 8; ++i)
	{
		const int32 Row = i / 4;
		const int32 Col = i % 4;
		FBadgeWidgets& BW = BadgeWidgets[i];

		BadgeGrid->AddSlot(Col, Row)
		[
			SAssignNew(BW.RootContainer, SBorder)
			.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.CardBg")))
			.Padding(FMargin(0.0f))
			[
				SNew(SBox)
				.HeightOverride(24.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SBox)
						.WidthOverride(3.0f)
						[
							SAssignNew(BW.AccentBar, SBorder)
							.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
							.BorderBackgroundColor(DLSSColors::BadgeDarkBar)
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					.Padding(FMargin(6.0f, 0.0f, 4.0f, 0.0f))
					[
						SAssignNew(BW.LabelText, STextBlock)
						.Text(FText::FromString(TEXT("--")))
						.Font(FDLSSRuntimeUIStyle::GetFont(8, true))
						.ColorAndOpacity(DLSSColors::TextDisabled)
					]
				]
			]
		];
	}

	return SNew(SVerticalBox)
		// Header row with square toggle checkbox
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("实时状态监控")))
				.Font(FDLSSRuntimeUIStyle::GetFont(10, true))
				.ColorAndOpacity(DLSSColors::TextSecondary)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				BuildIconToggleControl(
					TAttribute<bool>::CreateLambda([this]() { return bStatusBarOpen; }),
					true,
					[this]()
					{
						bStatusBarOpen = !bStatusBarOpen;
						if (bStatusBarOpen)
						{
							RefreshTelemetryAndControls(-1.0f);
						}
					},
					TEXT("折叠或展开实时状态监控区域"))
			]
		]
		// Status Monitor Body
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
		[
			SAssignNew(StatusMonitorBody, SVerticalBox)
			.Visibility_Lambda([this]() { return bStatusBarOpen ? EVisibility::Visible : EVisibility::Collapsed; })
			// 3 KPI Cards
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.5f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					BuildKpiCard(DLSSColors::NvidiaGreen, TEXT("帧率 / 帧时"), KpiFpsPrimaryText, KpiFpsSecondaryText)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					BuildKpiCard(DLSSColors::Cyan, TEXT("渲染分辨率"), KpiResPrimaryText, KpiResSecondaryText)
				]
				+ SUniformGridPanel::Slot(2, 0)
				[
					BuildKpiCard(DLSSColors::KpiOrange, TEXT("REFLEX 延迟"), KpiReflexPrimaryText, KpiReflexSecondaryText)
				]
			]
			// 2x4 Three-State Feature Badges
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 4.0f, 0.0f, 2.0f))
			[
				BadgeGrid
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildCoreSections()
{
	// 1. DLSS-SR body
	TSharedRef<SWidget> SRBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("DLSS-SR / DLAA 模式"),
				BuildComboControl(
					SRModeCombo,
					SRModeItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedSRModeText); }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bDLSSPluginPresent && Snapshot.bSRSupported; }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							Bridge.SetSRMode(Item->EnumName, Item->EnumValue, GetViewportScreenRes());
							RefreshTelemetryAndControls(-1.0f);
						}
					}))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("渲染比例 (r.ScreenPercentage)"),
				BuildSliderWithReadout(
					33.0f, 100.0f, 1.0f,
					TAttribute<float>::CreateLambda([this]() { return CachedScreenPct; }),
					true,
					[this](float NewVal)
					{
						const float Rounded = FMath::RoundToFloat(NewVal);
						CachedScreenPct = Rounded;
						FDLSSRuntimeBridge::SetCVarFloat(TEXT("r.ScreenPercentage"), Rounded);
						Bridge.NotifyManualScreenPercentageChanged(Rounded);
					},
					[](float Val) { return FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Val))); }))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("DLSS-SR 模型预设"),
				BuildComboControl(
					SRPresetCombo,
					SRPresetItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedSRPresetText); }),
					TAttribute<bool>::CreateLambda([this]() { return FDLSSRuntimeBridge::DoesCVarExist(TEXT("r.NGX.DLSS.Preset")); }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							FDLSSRuntimeBridge::SetCVarInt(TEXT("r.NGX.DLSS.Preset"), Item->IntValue);
							SelectedSRPresetText = Item->DisplayText;
						}
					}))
		];

	// 2. DLSS-RR body
	TSharedRef<SWidget> RRBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("启用 DLSS 光线重建"),
				BuildIconToggleControl(
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bRRActive; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bRRSupported && Snapshot.bSRActive; }),
					[this]()
					{
						Bridge.SetRREnabled(!Snapshot.bRRActive);
						RefreshTelemetryAndControls(-1.0f);
					},
					TEXT("需先开启 DLSS-SR 且硬件支持光线重建")))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("DLSS-RR 模型预设"),
				BuildComboControl(
					RRPresetCombo,
					RRModePresetItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedRRPresetText); }),
					TAttribute<bool>::CreateLambda([this]() { return FDLSSRuntimeBridge::DoesCVarExist(TEXT("r.NGX.DLSSRR.Preset")); }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							FDLSSRuntimeBridge::SetCVarInt(TEXT("r.NGX.DLSSRR.Preset"), Item->IntValue);
							SelectedRRPresetText = Item->DisplayText;
						}
					}))
		];

	// 3. DLSS-FG / MFG body
	TSharedRef<SWidget> FGBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("帧生成模式"),
				BuildComboControl(
					FGModeCombo,
					FGModeItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedFGModeText); }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bStreamlineDLSSGPresent && Snapshot.bFGSupported; }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							Bridge.SetFGMode(Item->EnumName, Item->EnumValue);
							RefreshTelemetryAndControls(-1.0f);
						}
					}))
		];

	// 4. NVIDIA Reflex body
	TSharedRef<SWidget> ReflexBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("Reflex 模式"),
				BuildComboControl(
					ReflexModeCombo,
					ReflexModeItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedReflexModeText); }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bStreamlineReflexPresent && Snapshot.bReflexSupported; }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							if (Snapshot.bFGActive && Item->EnumName == TEXT("Off"))
							{
								RefreshTelemetryAndControls(-1.0f);
								return;
							}
							Bridge.SetReflexMode(Item->EnumName, Item->EnumValue);
							RefreshTelemetryAndControls(-1.0f);
						}
					}),
				TEXT("开启 DLSS-FG 期间 Reflex 仅可在“开启”与“开启并加速”间切换，无法关闭"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("最大帧率限制 (0=无限制)"),
				BuildSliderWithReadout(
					0.0f, 360.0f, 10.0f,
					TAttribute<float>::CreateLambda([this]() { return CachedMaxFPS; }),
					true,
					[this](float NewVal)
					{
						const float Stepped = FMath::RoundToFloat(NewVal / 10.0f) * 10.0f;
						CachedMaxFPS = Stepped;
						FDLSSRuntimeBridge::SetCVarFloat(TEXT("t.MaxFPS"), Stepped);
					},
					[](float Val)
					{
						const int32 IntVal = FMath::RoundToInt(Val / 10.0f) * 10;
						return IntVal <= 0 ? FText::FromString(TEXT("无限制")) : FText::FromString(FString::Printf(TEXT("%d"), IntVal));
					}))
		];

	// 5. NIS body
	TSharedRef<SWidget> NISBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("NIS 缩放模式 (与 DLSS 互斥)"),
				BuildComboControl(
					NISModeCombo,
					NISModeItems,
					TAttribute<FText>::CreateLambda([this]() { return FText::FromString(SelectedNISModeText); }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bNISPluginPresent && Snapshot.bNISSupported && !Snapshot.bSRActive; }),
					[this](FComboItemPtr Item)
					{
						if (Item.IsValid())
						{
							Bridge.SetNISMode(Item->EnumName, Item->EnumValue);
							RefreshTelemetryAndControls(-1.0f);
						}
					}))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("NIS 锐化强度 (可与 DLSS 共用)"),
				BuildSliderWithReadout(
					0.0f, 1.0f, 0.05f,
					TAttribute<float>::CreateLambda([this]() { return CachedNISSharpness; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bNISSupported; }),
					[this](float NewVal)
					{
						const float Stepped = FMath::RoundToFloat(NewVal * 20.0f) / 20.0f;
						CachedNISSharpness = Stepped;
						Bridge.SetNISSharpness(Stepped);
					},
					[](float Val) { return FText::FromString(FString::Printf(TEXT("%.2f"), Val)); }))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("NIS 自定义比例"),
				BuildSliderWithReadout(
					50.0f, 100.0f, 1.0f,
					TAttribute<float>::CreateLambda([this]() { return CachedNISCustomPct; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bNISSupported && !Snapshot.bSRActive && Snapshot.CurrentNISModeName == TEXT("Custom"); }),
					[this](float NewVal)
					{
						const float Rounded = FMath::RoundToFloat(NewVal);
						CachedNISCustomPct = Rounded;
						Bridge.SetNISCustomScreenPercentage(Rounded);
					},
					[](float Val) { return FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Val))); }))
		];

	// 6. DeepDVC body
	TSharedRef<SWidget> DeepDVCBody = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("启用动态亮丽"),
				BuildIconToggleControl(
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bDeepDVCActive; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bStreamlineDeepDVCPresent && Snapshot.bDeepDVCSupported; }),
					[this]()
					{
						Bridge.SetDeepDVCEnabled(!Snapshot.bDeepDVCActive);
						RefreshTelemetryAndControls(-1.0f);
					}))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("动态亮丽强度"),
				BuildSliderWithReadout(
					0.0f, 1.0f, 0.05f,
					TAttribute<float>::CreateLambda([this]() { return CachedDeepDVCIntensity; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bStreamlineDeepDVCPresent && Snapshot.bDeepDVCSupported && Snapshot.bDeepDVCActive; }),
					[this](float NewVal)
					{
						const float Stepped = FMath::RoundToFloat(NewVal * 20.0f) / 20.0f;
						CachedDeepDVCIntensity = Stepped;
						Bridge.SetDeepDVCIntensity(Stepped);
					},
					[](float Val) { return FText::FromString(FString::Printf(TEXT("%.2f"), Val)); }))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			BuildLabeledRow(
				TEXT("饱和度增强"),
				BuildSliderWithReadout(
					0.0f, 1.0f, 0.05f,
					TAttribute<float>::CreateLambda([this]() { return CachedDeepDVCSaturation; }),
					TAttribute<bool>::CreateLambda([this]() { return Snapshot.bStreamlineDeepDVCPresent && Snapshot.bDeepDVCSupported && Snapshot.bDeepDVCActive; }),
					[this](float NewVal)
					{
						const float Stepped = FMath::RoundToFloat(NewVal * 20.0f) / 20.0f;
						CachedDeepDVCSaturation = Stepped;
						Bridge.SetDeepDVCSaturationBoost(Stepped);
					},
					[](float Val) { return FText::FromString(FString::Printf(TEXT("%.2f"), Val)); }))
		];

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 4.0f))
		[
			BuildCollapsibleSection(DLSSColors::NvidiaGreen, TEXT("DLSS.Icon.SR"), TEXT("DLSS 超分辨率 / DLAA（DLSS-SR）"), &bSROpen, SRBody)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
		[
			BuildCollapsibleSection(DLSSColors::Cyan, TEXT("DLSS.Icon.RR"), TEXT("DLSS 光线重建（DLSS-RR）"), &bRROpen, RRBody)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
		[
			BuildCollapsibleSection(DLSSColors::Blue, TEXT("DLSS.Icon.FG"), TEXT("DLSS 帧生成 / 多帧生成（DLSS-FG / MFG）"), &bFGOpen, FGBody)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
		[
			BuildCollapsibleSection(DLSSColors::Red, TEXT("DLSS.Icon.Reflex"), TEXT("NVIDIA Reflex 低延迟"), &bReflexOpen, ReflexBody)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
		[
			BuildCollapsibleSection(DLSSColors::Orange, TEXT("DLSS.Icon.NIS"), TEXT("NVIDIA Image Scaling（NIS 缩放与锐化）"), &bNISOpen, NISBody)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 2.0f))
		[
			BuildCollapsibleSection(DLSSColors::Purple, TEXT("DLSS.Icon.DeepDVC"), TEXT("RTX 动态亮丽（DeepDVC）"), &bDeepDVCOpen, DeepDVCBody)
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildAdvancedSection()
{
	const TArray<TPair<int32, FString>> TriStateAutoChoices = {
		{ -1, TEXT("自动 (-1)") },
		{ 0, TEXT("关闭 (0)") },
		{ 1, TEXT("开启 (1)") }
	};
	const TArray<TPair<int32, FString>> MotionBlurChoices = {
		{ 0, TEXT("禁用 (0)") },
		{ 1, TEXT("全范围缩放 (1)") },
		{ 2, TEXT("自动修正 (2)") }
	};
	const TArray<TPair<int32, FString>> DynResChoices = {
		{ 0, TEXT("原生/固定 (0)") },
		{ 1, TEXT("启用调节 (1)") },
		{ 2, TEXT("高精度调节 (2)") }
	};
	const TArray<TPair<int32, FString>> NISHdrChoices = {
		{ -1, TEXT("自动 (-1)") },
		{ 0, TEXT("SDR (0)") },
		{ 1, TEXT("Linear HDR (1)") },
		{ 2, TEXT("PQ HDR (2)") }
	};
	const TArray<TPair<int32, FString>> NISHalfChoices = {
		{ -1, TEXT("自动 (-1)") },
		{ 0, TEXT("Float32 (0)") },
		{ 1, TEXT("FP16 类型1 (1)") },
		{ 2, TEXT("FP16 类型2 (2)") },
		{ 3, TEXT("FP16 类型3 (3)") }
	};

	auto MakeStatButton = [this](const FString& Label, const TCHAR* Cmd) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(&FDLSSRuntimeUIStyle::GetSubtleActionButtonStyle())
			.ClickMethod(EButtonClickMethod::MouseDown)
			.IsFocusable(false)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([this, Cmd]() -> FReply
			{
				FDLSSRuntimeBridge::ExecStatCommand(ResolveWorld(), Cmd);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FDLSSRuntimeUIStyle::GetFont(9, true))
				.ColorAndOpacity(DLSSColors::TextBright)
			];
	};

	// Category 1: DLSS-SR Super Resolution & Anti-Aliasing (6 CVars)
	TSharedRef<SWidget> AdvSRGroup = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("DLSS 内部自动曝光 (AutoExposure)"), TEXT("r.NGX.DLSS.AutoExposure")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarFloatSliderRow(TEXT("曝光缩放 (ExposureScale)"), TEXT("r.NGX.DLSS.ExposureScale"), 0.0f, 1.0f, 0.05f) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("反射时域抗锯齿 (Reflections.TAA)"), TEXT("r.NGX.DLSS.Reflections.TemporalAA")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("水面反射时域AA (WaterRefl.TAA)"), TEXT("r.NGX.DLSS.WaterReflections.TemporalAA")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("Alpha 通道超分 (EnableAlphaUpscaling)"), TEXT("r.NGX.DLSS.EnableAlphaUpscaling"), TriStateAutoChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("前景偏置遮罩 (BiasCurrentColorMask)"), TEXT("r.NGX.DLSS.BiasCurrentColorMask")) ];

	// Category 2: DLSS-RR Ray Reconstruction & Denoising (2 CVars)
	TSharedRef<SWidget> AdvRRGroup = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("内置降噪覆盖 (BuiltInDenoiserOverride)"), TEXT("r.NGX.DLSS.BuiltInDenoiserOverride"), TriStateAutoChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("RR 计算着色器解析 (GBufferResolve)"), TEXT("r.NGX.DLSS.GBufferResolve.Compute")) ];

	// Category 3: DLSS-FG / Streamline & Reflex (7 CVars)
	TSharedRef<SWidget> AdvFGGroup = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("FG 动态模糊时间缩放"), TEXT("r.Streamline.DLSSG.AdjustMotionBlurTimeScale"), MotionBlurChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("FG 标记 UI Alpha (TagUIColorAlpha)"), TEXT("r.Streamline.TagUIColorAlpha")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("FG 全屏菜单自动检测"), TEXT("r.Streamline.DLSSG.FullScreenMenuDetection")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("FG 动态分辨率模式"), TEXT("r.Streamline.DLSSG.DynamicResolutionMode"), DynResChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("FG 关闭时保留显存资源"), TEXT("r.Streamline.DLSSG.RetainResourcesWhenOff")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("FG 扩张高分辨率运动矢量"), TEXT("r.Streamline.DilateMotionVectors")) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("Reflex 接管帧率上限控制"), TEXT("t.Streamline.Reflex.HandleMaxTickRate")) ];

	// Category 4: NIS Scaling & Shaders (3 CVars)
	TSharedRef<SWidget> AdvNISGroup = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("NIS HDR 模式"), TEXT("r.NIS.HDRMode"), NISHdrChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntComboRow(TEXT("NIS 半精度着色器"), TEXT("r.NIS.HalfPrecision"), NISHalfChoices) ]
		+ SVerticalBox::Slot().AutoHeight()[ BuildCVarIntToggleRow(TEXT("NIS 自动 MipMap LOD 偏移"), TEXT("r.NIS.Upscaling.AutomaticMipMapLODBias")) ];

	TSharedRef<SWidget> AdvancedContent = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 2.0f))
		[
			BuildAdvancedSubGroup(DLSSColors::NvidiaGreen, TEXT("DLSS-SR 超分与抗锯齿"), &bAdvSROpen, AdvSRGroup)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 2.0f))
		[
			BuildAdvancedSubGroup(DLSSColors::Cyan, TEXT("DLSS-RR 光线重建与降噪"), &bAdvRROpen, AdvRRGroup)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 2.0f))
		[
			BuildAdvancedSubGroup(DLSSColors::Blue, TEXT("DLSS-FG / Streamline 与 Reflex"), &bAdvFGReflexOpen, AdvFGGroup)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 2.0f))
		[
			BuildAdvancedSubGroup(DLSSColors::Orange, TEXT("NIS 缩放与着色器"), &bAdvNISOpen, AdvNISGroup)
		]
		// Quick Stat Commands Bar
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(2.0f, 8.0f, 2.0f, 2.0f))
		[
			SNew(SUniformGridPanel)
			.SlotPadding(FMargin(3.0f, 0.0f))
			+ SUniformGridPanel::Slot(0, 0)[ MakeStatButton(TEXT("stat dlss"), TEXT("stat dlss")) ]
			+ SUniformGridPanel::Slot(1, 0)[ MakeStatButton(TEXT("stat dlssg"), TEXT("stat dlssg")) ]
			+ SUniformGridPanel::Slot(2, 0)[ MakeStatButton(TEXT("stat fps"), TEXT("stat fps")) ]
		];

	return BuildCollapsibleSection(
		DLSSColors::AdvancedGrey,
		TEXT("DLSS.Icon.Advanced"),
		TEXT("高级参数（CVar / 调试）"),
		&bAdvancedOpen,
		AdvancedContent,
		[this](bool bNowOpen)
		{
			if (bNowOpen)
			{
				bIsSyncingUI = true;
				for (const TFunction<void()>& Fn : AdvancedSyncCallbacks)
				{
					if (Fn) Fn();
				}
				bIsSyncingUI = false;
			}
		});
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildCollapsibleSection(
	const FLinearColor& BarColor,
	FName IconBrushName,
	const FString& Title,
	bool* OpenFlagPtr,
	const TSharedRef<SWidget>& BodyWidget,
	TFunction<void(bool)> OnToggledFn)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SButton)
			.ButtonStyle(&FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle())
			.ClickMethod(EButtonClickMethod::MouseDown)
			.IsFocusable(false)
			.ContentPadding(FMargin(0.0f))
			.OnClicked_Lambda([OpenFlagPtr, OnToggledFn]() -> FReply
			{
				if (OpenFlagPtr)
				{
					*OpenFlagPtr = !(*OpenFlagPtr);
					if (OnToggledFn)
					{
						OnToggledFn(*OpenFlagPtr);
					}
				}
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.HeightOverride(28.0f)
				[
					SNew(SBorder)
					.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.SectionHeaderBg")))
					.Padding(FMargin(0.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SBox)
							.WidthOverride(3.0f)
							[
								SNew(SBorder)
								.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
								.BorderBackgroundColor(BarColor)
							]
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(FMargin(8.0f, 0.0f, 6.0f, 0.0f))
						[
							SNew(SImage)
							.Image(FDLSSRuntimeUIStyle::GetBrush(IconBrushName))
							.ColorAndOpacity(FLinearColor::White)
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(Title))
							.Font(FDLSSRuntimeUIStyle::GetFont(10, true))
							.ColorAndOpacity(DLSSColors::TextBright)
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(STextBlock)
							.Text_Lambda([OpenFlagPtr]() { return FText::FromString((OpenFlagPtr && *OpenFlagPtr) ? TEXT("▼") : TEXT("▶")); })
							.Font(FDLSSRuntimeUIStyle::GetFont(9, true))
							.ColorAndOpacity(DLSSColors::TextSecondary)
						]
					]
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
		[
			SNew(SBox)
			.Visibility_Lambda([OpenFlagPtr]() { return (OpenFlagPtr && *OpenFlagPtr) ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BodyWidget
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildAdvancedSubGroup(
	const FLinearColor& BarColor,
	const FString& SubTitle,
	bool* OpenFlagPtr,
	const TSharedRef<SWidget>& BodyWidget)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SButton)
			.ButtonStyle(&FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle())
			.ClickMethod(EButtonClickMethod::MouseDown)
			.IsFocusable(false)
			.ContentPadding(FMargin(0.0f))
			.OnClicked_Lambda([OpenFlagPtr]() -> FReply
			{
				if (OpenFlagPtr)
				{
					*OpenFlagPtr = !(*OpenFlagPtr);
				}
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.HeightOverride(22.0f)
				[
					SNew(SBorder)
					.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.CardBg")))
					.Padding(FMargin(0.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SBox)
							.WidthOverride(2.0f)
							[
								SNew(SBorder)
								.BorderImage(FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Brush.White")))
								.BorderBackgroundColor(BarColor)
							]
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						.VAlign(VAlign_Center)
						.Padding(FMargin(8.0f, 0.0f, 6.0f, 0.0f))
						[
							SNew(STextBlock)
							.Text(FText::FromString(SubTitle))
							.Font(FDLSSRuntimeUIStyle::GetFont(8, true))
							.ColorAndOpacity(DLSSColors::TextSecondary)
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(STextBlock)
							.Text_Lambda([OpenFlagPtr]() { return FText::FromString((OpenFlagPtr && *OpenFlagPtr) ? TEXT("▼") : TEXT("▶")); })
							.Font(FDLSSRuntimeUIStyle::GetFont(8, true))
							.ColorAndOpacity(DLSSColors::TextMuted)
						]
					]
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(4.0f, 1.0f, 0.0f, 2.0f))
		[
			SNew(SBox)
			.Visibility_Lambda([OpenFlagPtr]() { return (OpenFlagPtr && *OpenFlagPtr) ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BodyWidget
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildLabeledRow(const FString& Label, const TSharedRef<SWidget>& ControlWidget, const FString& Tooltip)
{
	TSharedRef<STextBlock> LabelWidget = SNew(STextBlock)
		.Text(FText::FromString(Label))
		.Font(FDLSSRuntimeUIStyle::GetFont(9, false))
		.ColorAndOpacity(DLSSColors::TextSecondary);

	if (!Tooltip.IsEmpty())
	{
		LabelWidget->SetToolTipText(FText::FromString(Tooltip));
	}

	return SNew(SBox)
		.MinDesiredHeight(28.0f)
		.Padding(FMargin(6.0f, 2.0f, 2.0f, 2.0f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			.Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
			[
				LabelWidget
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(DLSSWidget_Private::ControlColumnWidth)
				[
					ControlWidget
				]
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildIconToggleControl(
	TAttribute<bool> IsCheckedAttr,
	TAttribute<bool> IsEnabledAttr,
	TFunction<void()> OnClickedFn,
	const FString& Tooltip)
{
	TSharedRef<SButton> Btn = SNew(SButton)
		.ButtonStyle(&FDLSSRuntimeUIStyle::GetBorderlessIconButtonStyle())
		.ClickMethod(EButtonClickMethod::MouseDown)
		.IsFocusable(false)
		.IsEnabled(IsEnabledAttr)
		.ContentPadding(FMargin(2.0f))
		.OnClicked_Lambda([OnClickedFn]() -> FReply
		{
			if (OnClickedFn)
			{
				OnClickedFn();
			}
			return FReply::Handled();
		})
		[
			SNew(SImage)
			.Image_Lambda([IsCheckedAttr]() -> const FSlateBrush*
			{
				return IsCheckedAttr.Get(false)
					? FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.CheckBoxOn"))
					: FDLSSRuntimeUIStyle::GetBrush(TEXT("DLSS.Icon.CheckBoxOff"));
			})
			.ColorAndOpacity_Lambda([IsEnabledAttr]() -> FSlateColor
			{
				return IsEnabledAttr.Get(true) ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.30f);
			})
		];

	if (!Tooltip.IsEmpty())
	{
		Btn->SetToolTipText(FText::FromString(Tooltip));
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNullWidget::NullWidget
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			Btn
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildSliderWithReadout(
	float MinVal,
	float MaxVal,
	float StepSize,
	TAttribute<float> ValueAttr,
	TAttribute<bool> IsEnabledAttr,
	TFunction<void(float)> OnChangedFn,
	TFunction<FText(float)> FormatTextFn)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
		[
			SNew(SSlider)
			.Style(&FDLSSRuntimeUIStyle::GetSliderStyle())
			.MinValue(MinVal)
			.MaxValue(MaxVal)
			.StepSize(StepSize)
			.IsEnabled(IsEnabledAttr)
			.Value(ValueAttr)
			.OnMouseCaptureBegin_Lambda([this]() { bIsDraggingSlider = true; })
			.OnMouseCaptureEnd_Lambda([this]() { bIsDraggingSlider = false; })
			.OnValueChanged_Lambda([this, OnChangedFn](float NewVal)
			{
				if (!bIsSyncingUI && OnChangedFn)
				{
					OnChangedFn(NewVal);
				}
			})
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(48.0f)
			[
				SNew(STextBlock)
				.Justification(ETextJustify::Right)
				.Font(FDLSSRuntimeUIStyle::GetFont(9, true))
				.ColorAndOpacity_Lambda([IsEnabledAttr]() -> FSlateColor
				{
					return IsEnabledAttr.Get(true) ? DLSSColors::TextBright : DLSSColors::TextDisabled;
				})
				.Text_Lambda([ValueAttr, FormatTextFn]() -> FText
				{
					return FormatTextFn ? FormatTextFn(ValueAttr.Get(0.0f)) : FText::GetEmpty();
				})
			]
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildComboControl(
	TSharedPtr<SComboBox<FComboItemPtr>>& OutCombo,
	TArray<FComboItemPtr>& ItemsSource,
	TAttribute<FText> CurrentTextAttr,
	TAttribute<bool> IsEnabledAttr,
	TFunction<void(FComboItemPtr)> OnSelectedFn)
{
	const bool bIsReflexCombo = (&OutCombo == &ReflexModeCombo);

	return SAssignNew(OutCombo, SComboBox<FComboItemPtr>)
		.ComboBoxStyle(&FDLSSRuntimeUIStyle::GetComboBoxStyle())
		.ItemStyle(&FDLSSRuntimeUIStyle::GetComboRowStyle())
		.OptionsSource(&ItemsSource)
		.IsEnabled(IsEnabledAttr)
		.OnGenerateWidget_Lambda([this, bIsReflexCombo](FComboItemPtr Item) -> TSharedRef<SWidget>
		{
			return SNew(SBox)
				.Padding(FMargin(6.0f, 3.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(Item.IsValid() ? Item->DisplayText : TEXT("")))
					.Font(FDLSSRuntimeUIStyle::GetFont(9, false))
					.ColorAndOpacity_Lambda([this, bIsReflexCombo, Item]() -> FSlateColor
					{
						if (bIsReflexCombo && Snapshot.bFGActive && Item.IsValid() && Item->EnumName == TEXT("Off"))
						{
							return DLSSColors::TextDisabled;
						}
						return DLSSColors::TextBright;
					})
				];
		})
		.OnSelectionChanged_Lambda([this, OnSelectedFn](FComboItemPtr SelectedItem, ESelectInfo::Type SelectInfo)
		{
			if (!bIsSyncingUI && SelectInfo != ESelectInfo::Direct && OnSelectedFn)
			{
				OnSelectedFn(SelectedItem);
			}
		})
		[
			SNew(STextBlock)
			.Text(CurrentTextAttr)
			.Font(FDLSSRuntimeUIStyle::GetFont(9, false))
			.ColorAndOpacity_Lambda([IsEnabledAttr]() -> FSlateColor
			{
				return IsEnabledAttr.Get(true) ? DLSSColors::TextBright : DLSSColors::TextDisabled;
			})
		];
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildCVarIntToggleRow(const FString& Label, const TCHAR* CVarName, const FString& Tooltip)
{
	const FString Key(CVarName);
	CachedCVarInts.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarInt(CVarName, 0);

	AdvancedSyncCallbacks.Add([this, Key, NameStr = FString(CVarName)]()
	{
		CachedCVarInts.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarInt(*NameStr, 0);
	});

	return BuildLabeledRow(
		Label,
		BuildIconToggleControl(
			TAttribute<bool>::CreateLambda([this, Key]() { return CachedCVarInts.FindRef(Key) != 0; }),
			TAttribute<bool>::CreateLambda([NameStr = FString(CVarName)]() { return FDLSSRuntimeBridge::DoesCVarExist(*NameStr); }),
			[this, Key, NameStr = FString(CVarName)]()
			{
				const int32 NextVal = (CachedCVarInts.FindRef(Key) == 0) ? 1 : 0;
				CachedCVarInts.FindOrAdd(Key) = NextVal;
				FDLSSRuntimeBridge::SetCVarInt(*NameStr, NextVal);
			}),
		Tooltip);
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildCVarIntComboRow(
	const FString& Label,
	const TCHAR* CVarName,
	const TArray<TPair<int32, FString>>& Choices,
	const FString& Tooltip)
{
	const FString Key(CVarName);
	TSharedPtr<TArray<FComboItemPtr>> ItemsPtr = MakeShared<TArray<FComboItemPtr>>();
	for (const auto& Pair : Choices)
	{
		FComboItemPtr Item = MakeShared<FDLSSComboItem>();
		Item->IntValue = Pair.Key;
		Item->DisplayText = Pair.Value;
		ItemsPtr->Add(Item);
	}

	CachedCVarInts.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarInt(CVarName, Choices.Num() > 0 ? Choices[0].Key : 0);

	AdvancedSyncCallbacks.Add([this, Key, NameStr = FString(CVarName)]()
	{
		if (FDLSSRuntimeBridge::DoesCVarExist(*NameStr))
		{
			CachedCVarInts.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarInt(*NameStr, 0);
		}
	});

	TSharedRef<SComboBox<FComboItemPtr>> ComboWidget = SNew(SComboBox<FComboItemPtr>)
		.ComboBoxStyle(&FDLSSRuntimeUIStyle::GetComboBoxStyle())
		.ItemStyle(&FDLSSRuntimeUIStyle::GetComboRowStyle())
		.OptionsSource(ItemsPtr.Get())
		.IsEnabled_Lambda([NameStr = FString(CVarName)]() { return FDLSSRuntimeBridge::DoesCVarExist(*NameStr); })
		.OnGenerateWidget_Lambda([](FComboItemPtr Item) -> TSharedRef<SWidget>
		{
			return SNew(SBox)
				.Padding(FMargin(6.0f, 3.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(Item.IsValid() ? Item->DisplayText : TEXT("")))
					.Font(FDLSSRuntimeUIStyle::GetFont(9, false))
					.ColorAndOpacity(DLSSColors::TextBright)
				];
		})
		.OnSelectionChanged_Lambda([this, Key, NameStr = FString(CVarName), ItemsPtr](FComboItemPtr Selected, ESelectInfo::Type SelectInfo)
		{
			if (!bIsSyncingUI && SelectInfo != ESelectInfo::Direct && Selected.IsValid())
			{
				CachedCVarInts.FindOrAdd(Key) = Selected->IntValue;
				FDLSSRuntimeBridge::SetCVarInt(*NameStr, Selected->IntValue);
			}
		})
		[
			SNew(STextBlock)
			.Font(FDLSSRuntimeUIStyle::GetFont(9, false))
			.ColorAndOpacity_Lambda([NameStr = FString(CVarName)]() -> FSlateColor
			{
				return FDLSSRuntimeBridge::DoesCVarExist(*NameStr) ? DLSSColors::TextBright : DLSSColors::TextDisabled;
			})
			.Text_Lambda([this, Key, ItemsPtr]() -> FText
			{
				const int32 CurVal = CachedCVarInts.FindRef(Key);
				for (const FComboItemPtr& It : *ItemsPtr)
				{
					if (It.IsValid() && It->IntValue == CurVal)
					{
						return FText::FromString(It->DisplayText);
					}
				}
				return FText::FromString(FString::Printf(TEXT("%d"), CurVal));
			})
		];

	return BuildLabeledRow(Label, ComboWidget, Tooltip);
}

TSharedRef<SWidget> SDLSSRuntimeSettingsWidget::BuildCVarFloatSliderRow(
	const FString& Label,
	const TCHAR* CVarName,
	float MinVal,
	float MaxVal,
	float StepSize,
	const FString& Tooltip)
{
	const FString Key(CVarName);
	CachedCVarFloats.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarFloat(CVarName, 1.0f);

	AdvancedSyncCallbacks.Add([this, Key, NameStr = FString(CVarName)]()
	{
		if (FDLSSRuntimeBridge::DoesCVarExist(*NameStr))
		{
			CachedCVarFloats.FindOrAdd(Key) = FDLSSRuntimeBridge::GetCVarFloat(*NameStr, 1.0f);
		}
	});

	return BuildLabeledRow(
		Label,
		BuildSliderWithReadout(
			MinVal, MaxVal, StepSize,
			TAttribute<float>::CreateLambda([this, Key]() { return CachedCVarFloats.FindRef(Key); }),
			TAttribute<bool>::CreateLambda([NameStr = FString(CVarName)]() { return FDLSSRuntimeBridge::DoesCVarExist(*NameStr); }),
			[this, Key, NameStr = FString(CVarName)](float NewVal)
			{
				const float Stepped = FMath::RoundToFloat(NewVal * 20.0f) / 20.0f;
				CachedCVarFloats.FindOrAdd(Key) = Stepped;
				FDLSSRuntimeBridge::SetCVarFloat(*NameStr, Stepped);
			},
			[](float Val) { return FText::FromString(FString::Printf(TEXT("%.2f"), Val)); }),
		Tooltip);
}

void SDLSSRuntimeSettingsWidget::RebuildDynamicComboOptions()
{
	// 1. DLSS-SR Modes
	SRModeItems.Reset();
	TArray<FDLSSModeOption> SROpts;
	Bridge.GetSupportedSRModes(SROpts);
	for (const FDLSSModeOption& O : SROpts)
	{
		FComboItemPtr Item = MakeShared<FDLSSComboItem>();
		Item->EnumName = O.EnumName;
		Item->EnumValue = O.EnumValue;
		Item->DisplayText = O.DisplayName;
		SRModeItems.Add(Item);
	}

	// 2. DLSS-SR Presets
	SRPresetItems = {
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("默认 (0)"), TEXT(""), 0, 0 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset F (6 - 旧版)"), TEXT(""), 6, 6 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset J (10 - Transformer)"), TEXT(""), 10, 10 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset K (11 - 默认推荐)"), TEXT(""), 11, 11 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset L (12 - 超级性能)"), TEXT(""), 12, 12 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset M (13 - 性能推荐)"), TEXT(""), 13, 13 })
	};

	// 3. DLSS-RR Presets
	RRModePresetItems = {
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("默认 (0)"), TEXT(""), 0, 0 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset D (4 - Transformer)"), TEXT(""), 4, 4 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset E (5 - 支持DoF引导)"), TEXT(""), 5, 5 }),
		MakeShared<FDLSSComboItem>(FDLSSComboItem{ TEXT("Preset F (6 - RR2默认)"), TEXT(""), 6, 6 })
	};

	// 4. DLSS-FG Modes
	FGModeItems.Reset();
	TArray<FDLSSModeOption> FGOpts;
	Bridge.GetSupportedFGModes(FGOpts);
	for (const FDLSSModeOption& O : FGOpts)
	{
		FComboItemPtr Item = MakeShared<FDLSSComboItem>();
		Item->EnumName = O.EnumName;
		Item->EnumValue = O.EnumValue;
		Item->DisplayText = O.DisplayName;
		FGModeItems.Add(Item);
	}

	// 5. Reflex Modes
	ReflexModeItems.Reset();
	TArray<FDLSSModeOption> ReflexOpts;
	Bridge.GetSupportedReflexModes(ReflexOpts);
	for (const FDLSSModeOption& O : ReflexOpts)
	{
		FComboItemPtr Item = MakeShared<FDLSSComboItem>();
		Item->EnumName = O.EnumName;
		Item->EnumValue = O.EnumValue;
		Item->DisplayText = O.DisplayName;
		ReflexModeItems.Add(Item);
	}

	// 6. NIS Modes
	NISModeItems.Reset();
	TArray<FDLSSModeOption> NISOpts;
	Bridge.GetSupportedNISModes(NISOpts);
	for (const FDLSSModeOption& O : NISOpts)
	{
		FComboItemPtr Item = MakeShared<FDLSSComboItem>();
		Item->EnumName = O.EnumName;
		Item->EnumValue = O.EnumValue;
		Item->DisplayText = O.DisplayName;
		NISModeItems.Add(Item);
	}
}

uint32 SDLSSRuntimeSettingsWidget::ComputePluginPresenceMask() const
{
	uint32 Mask = 0;
	if (Snapshot.bDLSSPluginPresent) Mask |= 1u << 0;
	if (Snapshot.bStreamlineDLSSGPresent) Mask |= 1u << 1;
	if (Snapshot.bStreamlineReflexPresent) Mask |= 1u << 2;
	if (Snapshot.bStreamlineDeepDVCPresent) Mask |= 1u << 3;
	if (Snapshot.bNISPluginPresent) Mask |= 1u << 4;
	if (Snapshot.bSRSupported) Mask |= 1u << 5;
	if (Snapshot.bFGSupported) Mask |= 1u << 6;
	if (Snapshot.bReflexSupported) Mask |= 1u << 7;
	if (Snapshot.bNISSupported) Mask |= 1u << 8;
	return Mask;
}

void SDLSSRuntimeSettingsWidget::RefreshTelemetryAndControls(float DeltaTimeForFPS)
{
	Bridge.GatherSnapshot(ResolveWorld(), Snapshot, DeltaTimeForFPS);

	const uint32 CurrentMask = ComputePluginPresenceMask();
	if (CurrentMask != LastPluginPresenceMask)
	{
		LastPluginPresenceMask = CurrentMask;
		RebuildDynamicComboOptions();
		if (SRModeCombo.IsValid()) SRModeCombo->RefreshOptions();
		if (FGModeCombo.IsValid()) FGModeCombo->RefreshOptions();
		if (ReflexModeCombo.IsValid()) ReflexModeCombo->RefreshOptions();
		if (NISModeCombo.IsValid()) NISModeCombo->RefreshOptions();
	}

	bIsSyncingUI = true;

	// Sync KPIs when status monitor is expanded
	if (bStatusBarOpen && KpiFpsPrimaryText.IsValid())
	{
		// KPI 1: FPS / Frame Time
		if (Snapshot.bFGActiveAndGenerating)
		{
			KpiFpsPrimaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f FPS"), Snapshot.FGOutputFPS)));
			KpiFpsSecondaryText->SetText(FText::FromString(FString::Printf(TEXT("原生 %.1f · %dX"), Snapshot.EngineFPS, Snapshot.FGFramesPresented)));
		}
		else if (Snapshot.bFGActive)
		{
			KpiFpsPrimaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f FPS"), Snapshot.EngineFPS)));
			KpiFpsSecondaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f ms · 1X"), Snapshot.FrameMs)));
		}
		else
		{
			KpiFpsPrimaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f FPS"), Snapshot.EngineFPS)));
			KpiFpsSecondaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f ms"), Snapshot.FrameMs)));
		}

		// KPI 2: Render Resolution
		const FText RW = FormatNumberWithCommas(Snapshot.RenderW);
		const FText RH = FormatNumberWithCommas(Snapshot.RenderH);
		const FText VW = FormatNumberWithCommas(Snapshot.ViewportW);
		const FText VH = FormatNumberWithCommas(Snapshot.ViewportH);
		KpiResPrimaryText->SetText(FText::FromString(FString::Printf(TEXT("%s×%s"), *RW.ToString(), *RH.ToString())));
		KpiResSecondaryText->SetText(FText::FromString(FString::Printf(TEXT("%d%% → %s×%s"),
			FMath::RoundToInt(Snapshot.ScreenPercentage), *VW.ToString(), *VH.ToString())));

		// KPI 3: Reflex Latency
		if (Snapshot.bReflexSupported && Snapshot.bReflexActive)
		{
			KpiReflexPrimaryText->SetText(FText::FromString(FString::Printf(TEXT("%.1f ms"), Snapshot.ReflexTotalMs)));
			KpiReflexSecondaryText->SetText(FText::FromString(FString::Printf(TEXT("G %.1f · R %.1f"), Snapshot.ReflexGameMs, Snapshot.ReflexRenderMs)));
		}
		else if (Snapshot.bReflexSupported)
		{
			KpiReflexPrimaryText->SetText(FText::FromString(TEXT("已关闭")));
			KpiReflexSecondaryText->SetText(FText::FromString(TEXT("未统计延迟")));
		}
		else
		{
			KpiReflexPrimaryText->SetText(FText::FromString(TEXT("--")));
			KpiReflexSecondaryText->SetText(FText::FromString(TEXT("Reflex 不可用")));
		}

		// Sync 8 three-state badges
		for (int32 i = 0; i < 8 && i < Snapshot.Badges.Num(); ++i)
		{
			const FDLSSBadgeState& BS = Snapshot.Badges[i];
			FBadgeWidgets& BW = BadgeWidgets[i];
			if (!BW.LabelText.IsValid() || !BW.AccentBar.IsValid() || !BW.RootContainer.IsValid())
			{
				continue;
			}
			BW.LabelText->SetText(FText::FromString(BS.Label));
			BW.RootContainer->SetToolTipText(FText::FromString(BS.Tooltip));

			if (BS.bSupported && BS.bActive)
			{
				BW.AccentBar->SetBorderBackgroundColor(DLSSColors::NvidiaGreen);
				BW.LabelText->SetColorAndOpacity(DLSSColors::TextBright);
			}
			else if (BS.bSupported)
			{
				BW.AccentBar->SetBorderBackgroundColor(DLSSColors::NeutralGreyBar);
				BW.LabelText->SetColorAndOpacity(DLSSColors::TextSecondary);
			}
			else
			{
				BW.AccentBar->SetBorderBackgroundColor(DLSSColors::BadgeDarkBar);
				BW.LabelText->SetColorAndOpacity(DLSSColors::TextDisabled);
			}
		}
	}

	// Sync sliders & comboboxes (do not fight active slider drags or open dropdown popups)
	if (!bIsDraggingSlider)
	{
		CachedScreenPct = Snapshot.ScreenPercentage;
		CachedMaxFPS = Snapshot.CurrentMaxFPS;
		CachedNISSharpness = Snapshot.CurrentNISSharpness;
		CachedNISCustomPct = Snapshot.CurrentNISCustomPct;
		CachedDeepDVCIntensity = Snapshot.CurrentDeepDVCIntensity;
		CachedDeepDVCSaturation = Snapshot.CurrentDeepDVCSaturation;
	}

	auto SyncComboByEnum = [](const TArray<FComboItemPtr>& Items, const TSharedPtr<SComboBox<FComboItemPtr>>& Combo, const FString& TargetEnum, FString& OutDisplayText)
	{
		for (const FComboItemPtr& It : Items)
		{
			if (It.IsValid() && It->EnumName == TargetEnum)
			{
				OutDisplayText = It->DisplayText;
				if (Combo.IsValid() && !Combo->IsOpen() && Combo->GetSelectedItem() != It)
				{
					Combo->SetSelectedItem(It);
				}
				return;
			}
		}
		if (Items.Num() > 0 && Items[0].IsValid())
		{
			OutDisplayText = Items[0]->DisplayText;
		}
	};

	auto SyncComboByInt = [](const TArray<FComboItemPtr>& Items, const TSharedPtr<SComboBox<FComboItemPtr>>& Combo, int32 TargetVal, FString& OutDisplayText)
	{
		for (const FComboItemPtr& It : Items)
		{
			if (It.IsValid() && It->IntValue == TargetVal)
			{
				OutDisplayText = It->DisplayText;
				if (Combo.IsValid() && !Combo->IsOpen() && Combo->GetSelectedItem() != It)
				{
					Combo->SetSelectedItem(It);
				}
				return;
			}
		}
		if (Items.Num() > 0 && Items[0].IsValid())
		{
			OutDisplayText = Items[0]->DisplayText;
		}
	};

	SyncComboByEnum(SRModeItems, SRModeCombo, Snapshot.CurrentSRModeName, SelectedSRModeText);
	SyncComboByInt(SRPresetItems, SRPresetCombo, FDLSSRuntimeBridge::GetCVarInt(TEXT("r.NGX.DLSS.Preset"), 0), SelectedSRPresetText);
	SyncComboByInt(RRModePresetItems, RRPresetCombo, FDLSSRuntimeBridge::GetCVarInt(TEXT("r.NGX.DLSSRR.Preset"), 0), SelectedRRPresetText);
	SyncComboByEnum(FGModeItems, FGModeCombo, Snapshot.CurrentFGModeName, SelectedFGModeText);
	SyncComboByEnum(ReflexModeItems, ReflexModeCombo, Snapshot.CurrentReflexModeName, SelectedReflexModeText);
	SyncComboByEnum(NISModeItems, NISModeCombo, Snapshot.CurrentNISModeName, SelectedNISModeText);

	if (bAdvancedOpen && !bIsDraggingSlider)
	{
		for (const TFunction<void()>& Fn : AdvancedSyncCallbacks)
		{
			if (Fn)
			{
				Fn();
			}
		}
	}

	bIsSyncingUI = false;
}

FText SDLSSRuntimeSettingsWidget::FormatNumberWithCommas(int32 Value)
{
	return FText::AsNumber(Value);
}
