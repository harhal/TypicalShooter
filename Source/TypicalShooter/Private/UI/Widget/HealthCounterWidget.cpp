#include "UI/Widget/HealthCounterWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthDisplay.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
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
	return Text.ToSharedRef();
}

const UAbilitySystemComponent* UHealthCounterWidget::GetPawnAsc() const
{
	const APlayerController* Player = GetOwningPlayer();
	return Player ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Player->GetPawn()) : nullptr;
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
	const UAbilitySystemComponent* Asc = GetPawnAsc();
	if (!Asc || !HealthDisplay::GetHealth(*Asc, Health, Max))
	{
		return HudColors::ForHealth(0.f, 0.f);
	}
	return HudColors::ForHealth(Health, Max);
}
