#include "UI/Widget/HealthCounterWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Brushes/SlateColorBrush.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthDisplay.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void UHealthCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Text.Reset();
}

TSharedRef<SWidget> UHealthCounterWidget::RebuildWidget()
{
	Text = SNew(STextBlock)
		.Font(HudStyle::Font(FontRole))
		.ColorAndOpacity(TAttribute<FSlateColor>::Create(TAttribute<FSlateColor>::FGetter::CreateUObject(this, &UHealthCounterWidget::GetColor)))
		.ShadowOffset(FVector2D(1.f, 1.f))
		.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UHealthCounterWidget::GetText)));

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[BuildBar()]
		];
}

TSharedRef<SWidget> UHealthCounterWidget::BuildBar()
{
	// Flat pixel bar: panel-coloured track, white fill tinted per frame, frame-coloured border.
	BarStyle = FProgressBarStyle()
		.SetBackgroundImage(FSlateColorBrush(HudStyle::Color(EHudColor::Panel)))
		.SetFillImage(FSlateColorBrush(FLinearColor::White))
		.SetMarqueeImage(FSlateColorBrush(FLinearColor::White));
	FrameBrush = FSlateColorBrush(HudStyle::Color(EHudColor::Frame));

	return SNew(SBorder)
		.BorderImage(&FrameBrush)
		.Padding(BarFrame)
		[
			SNew(SBox)
			.WidthOverride(BarSize.X)
			.HeightOverride(BarSize.Y)
			[
				SNew(SProgressBar)
				.Style(&BarStyle)
				.BarFillType(EProgressBarFillType::LeftToRight)
				.Percent(TAttribute<TOptional<float>>::Create(TAttribute<TOptional<float>>::FGetter::CreateUObject(this, &UHealthCounterWidget::GetBarPercent)))
				.FillColorAndOpacity(TAttribute<FSlateColor>::Create(TAttribute<FSlateColor>::FGetter::CreateUObject(this, &UHealthCounterWidget::GetColor)))
			]
		];
}

const UAbilitySystemComponent* UHealthCounterWidget::GetPawnAsc() const
{
	const APlayerController* Player = GetOwningPlayer();
	return Player ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Player->GetPawn()) : nullptr;
}

bool UHealthCounterWidget::GetHealth(float& OutHealth, float& OutMax) const
{
	const UAbilitySystemComponent* Asc = GetPawnAsc();
	return Asc && HealthDisplay::GetHealth(*Asc, OutHealth, OutMax);
}

TOptional<float> UHealthCounterWidget::GetBarPercent() const
{
	float Health = 0.f;
	float Max = 0.f;
	return GetHealth(Health, Max) ? HealthDisplay::GetFraction(Health, Max) : 0.f;
}

FText UHealthCounterWidget::GetText() const
{
	const UAbilitySystemComponent* Asc = GetPawnAsc();
	return Asc ? HealthDisplay::GetHealthText(*Asc) : FText::GetEmpty();
}

FSlateColor UHealthCounterWidget::GetColor() const
{
	float Health = 0.f;
	float Max = 0.f;
	return GetHealth(Health, Max) ? HudColors::ForHealth(Health, Max) : HudColors::ForHealth(0.f, 0.f);
}
