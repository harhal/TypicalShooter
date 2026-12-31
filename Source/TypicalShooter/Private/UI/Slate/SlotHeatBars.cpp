#include "UI/Slate/SlotHeatBars.h"

#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SSlotHeatBars::Construct(const FArguments& InArgs)
{
	Clock = InArgs._Clock;
	FontRole = InArgs._FontRole;
	BarSize = InArgs._BarSize;
	BarStyle.Init();
	ChildSlot[SAssignNew(Rows, SVerticalBox)];
}

void SSlotHeatBars::SetHeats(const TArray<FHudSlotHeat>& InHeats)
{
	const bool bSameRows = Heats.Num() == InHeats.Num();
	Heats = InHeats;
	PushTime = Clock ? Clock() : 0.0;
	if (bSameRows)
	{
		return; // the rows ask for what they show
	}
	Rows->ClearChildren();
	for (int32 Row = 0; Row < Heats.Num(); ++Row)
	{
		Rows->AddSlot().AutoHeight()[BuildRow(Row)];
	}
}

TSharedRef<SWidget> SSlotHeatBars::BuildRow(const int32 Row)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	const float Line = HudStyle::Space(EHudSpace::Line);
	const FMargin ColumnPadding(0.f, Line, HudStyle::Space(EHudSpace::Group), Line);
	return SNew(SHorizontalBox)
		.Visibility(EVisibility::HitTestInvisible)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(ColumnPadding)
		[
			SNew(SBox)
			.MinDesiredWidth(Settings.SlotNameWidth)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(FontRole))
				.ColorAndOpacity(this, &SSlotHeatBars::GetNameColor, Row)
				.Text_Lambda([this, Row] { return Find(Row).Name; })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(ColumnPadding)
		[
			SNew(SBox)
			.MinDesiredWidth(Settings.SlotStatusWidth)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(FontRole))
				.ColorAndOpacity(this, &SSlotHeatBars::GetBarColor, Row)
				.Text(this, &SSlotHeatBars::GetStatusText, Row)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SOverlay)
			.Visibility(this, &SSlotHeatBars::GetBarVisibility, Row)
			+ SOverlay::Slot()
			[
				HudBar::Make(BarStyle, BarSize, Settings.BarFrame,
					TAttribute<TOptional<float>>::CreateSPLambda(this, [this, Row] { return TOptional<float>(GetFraction(Row)); }),
					TAttribute<FSlateColor>::CreateSP(this, &SSlotHeatBars::GetBarColor, Row))
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).Padding(TAttribute<FMargin>::CreateSP(this, &SSlotHeatBars::GetMarkPadding, Row))
			[
				BuildMark(Row)
			]
		];
}

TSharedRef<SWidget> SSlotHeatBars::BuildMark(const int32 Row)
{
	// Two posts, the edges of the window: the end of the heat is seen moving between them.
	const auto Post = [this, Row]
	{
		return SNew(SBox)
			.WidthOverride(UCombatHudSettings::Get().OverheatPostWidth)
			[
				SNew(SImage).Image(HudStyle::WhiteBrush()).ColorAndOpacity(this, &SSlotHeatBars::GetMarkColor, Row)
			];
	};
	return SNew(SBox)
		.Visibility(this, &SSlotHeatBars::GetMarkVisibility, Row)
		.WidthOverride(this, &SSlotHeatBars::GetMarkWidth, Row)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left)[Post()]
			+ SOverlay::Slot().HAlign(HAlign_Right)[Post()]
		];
}

const FHudSlotHeat& SSlotHeatBars::Find(const int32 Row) const
{
	static const FHudSlotHeat None;
	return Heats.IsValidIndex(Row) ? Heats[Row] : None;
}

float SSlotHeatBars::GetElapsed() const
{
	return Clock ? static_cast<float>(Clock() - PushTime) : 0.f;
}

float SSlotHeatBars::GetFraction(const int32 Row) const
{
	return Find(Row).GetFraction(GetElapsed());
}

FText SSlotHeatBars::GetStatusText(const int32 Row) const
{
	return Find(Row).IsJammed(GetElapsed()) ? UCombatHudSettings::Get().JammedText : Find(Row).Status;
}

FSlateColor SSlotHeatBars::GetNameColor(const int32 Row) const
{
	return HudStyle::Color(Find(Row).bActive ? EHudColor::Text : EHudColor::TextDim);
}

FSlateColor SSlotHeatBars::GetBarColor(const int32 Row) const
{
	return HudColors::ForSlotHeat(Find(Row).bUnable || Find(Row).IsJammed(GetElapsed()));
}

EVisibility SSlotHeatBars::GetBarVisibility(const int32 Row) const
{
	return Find(Row).bHeats ? EVisibility::HitTestInvisible : EVisibility::Hidden;
}

EVisibility SSlotHeatBars::GetMarkVisibility(const int32 Row) const
{
	return Find(Row).HasWindow(GetElapsed()) ? EVisibility::HitTestInvisible : EVisibility::Hidden;
}

FSlateColor SSlotHeatBars::GetMarkColor(const int32 Row) const
{
	return HudColors::ForOverheatMark(Find(Row).IsWindowOpen(GetElapsed()));
}

FMargin SSlotHeatBars::GetMarkPadding(const int32 Row) const
{
	return FMargin(UCombatHudSettings::Get().BarFrame + Find(Row).WindowTo * BarSize.X, 0.f, 0.f, 0.f);
}

FOptionalSize SSlotHeatBars::GetMarkWidth(const int32 Row) const
{
	const FHudSlotHeat& Heat = Find(Row);
	return FOptionalSize((Heat.WindowFrom - Heat.WindowTo) * BarSize.X);
}
