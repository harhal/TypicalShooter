#include "UI/Slate/HealthCounter.h"

#include "Shooting/HealthDisplay.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SHealthCounter::Construct(const FArguments& InArgs)
{
	BarStyle.Init();
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(InArgs._PanelBrush ? InArgs._PanelBrush : FStyleDefaults::GetNoBrush())
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(InArgs._FontRole))
				.ColorAndOpacity(this, &SHealthCounter::GetColor)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text(this, &SHealthCounter::GetText)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, HudStyle::Space(EHudSpace::Line), 0.f, 0.f)
			[
				HudBar::Make(BarStyle, InArgs._BarSize, InArgs._BarFrame,
					TAttribute<TOptional<float>>::CreateSP(this, &SHealthCounter::GetFraction),
					TAttribute<FSlateColor>::CreateSP(this, &SHealthCounter::GetColor))
			]
		]
	];
}

void SHealthCounter::SetHealth(const FHudHealth& InHealth)
{
	Health = InHealth;
}

FText SHealthCounter::GetText() const
{
	return Health.Max > 0.f ? HealthDisplay::FormatHealth(GetDefault<UHudStyleSettings>()->HealthFormat, Health.Health, Health.Max) : FText::GetEmpty();
}

TOptional<float> SHealthCounter::GetFraction() const
{
	return HealthDisplay::GetFraction(Health.Health, Health.Max);
}

FSlateColor SHealthCounter::GetColor() const
{
	return HudColors::ForHealth(Health.Health, Health.Max);
}
