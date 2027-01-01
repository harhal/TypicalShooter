#include "UI/Slate/BossHealthBar.h"

#include "Shooting/HealthDisplay.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Slate/StunBar.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SBossHealthBar::Construct(const FArguments& InArgs)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	BarStyle.Init();
	ChildSlot
	[
		SAssignNew(Content, SBorder)
		.BorderImage(InArgs._PanelBrush ? InArgs._PanelBrush : FStyleDefaults::GetNoBrush())
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(Settings.BossNameFont))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
				.Text(this, &SBossHealthBar::GetName)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, HudStyle::Space(EHudSpace::Line), 0.f, 0.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					HudBar::Make(BarStyle, Settings.BossBarSize, Settings.BarFrame,
						TAttribute<TOptional<float>>::CreateSPLambda(this, [this]() { return TOptional<float>(GetFraction()); }),
						FSlateColor(HudStyle::Color(Settings.BossBarColor)))
				]
				+ SOverlay::Slot().Padding(Settings.BarFrame)
				[
					SAssignNew(Notches, SCanvas)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(StunBar, SStunBar)
				.Size(FVector2D(Settings.BossBarSize.X, Settings.BossStunThickness))
				.Now(InArgs._Now)
			]
		]
	];
	SetBoss(FHudBoss());
}

void SBossHealthBar::SetBoss(const FHudBoss& InBoss)
{
	const bool bSameNotches = Boss.PhaseMarks == InBoss.PhaseMarks;
	Boss = InBoss;
	StunBar->SetStun(Boss.Stun);
	if (!bSameNotches)
	{
		BuildNotches();
	}
	Content->SetVisibility(Boss.IsFighting() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}

bool SBossHealthBar::IsShown() const
{
	return GetVisibility().IsVisible() && Content->GetVisibility().IsVisible();
}

float SBossHealthBar::GetFraction() const
{
	return HealthDisplay::GetFraction(Boss.Health.Health, Boss.Health.Max);
}

TArray<float> SBossHealthBar::GetNotches() const
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	TArray<float> Edges;
	for (const float Mark : Boss.PhaseMarks)
	{
		Edges.Add(FMath::RoundToFloat(Mark * Settings.BossBarSize.X - 0.5f * Settings.BossNotchWidth));
	}
	return Edges;
}

FLinearColor SBossHealthBar::GetNotchColor(const int32 Index) const
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	return HudStyle::Color(Index < Boss.PhasesBegun ? Settings.BossPastNotchColor : Settings.BossNotchColor);
}

void SBossHealthBar::BuildNotches()
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	Notches->ClearChildren();
	const TArray<float> Edges = GetNotches();
	for (int32 Index = 0; Index < Edges.Num(); ++Index)
	{
		Notches->AddSlot()
		.Position(FVector2D(Edges[Index], 0.0))
		.Size(FVector2D(Settings.BossNotchWidth, Settings.BossBarSize.Y))
		[
			SNew(SImage)
			.Image(&BarStyle.Bar.FillImage)
			.ColorAndOpacity_Lambda([this, Index]() { return FSlateColor(GetNotchColor(Index)); })
		];
	}
}
