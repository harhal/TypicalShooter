#include "LevelGen/ExitHologramComponent.h"

#include "UI/Widget/ExitHologramWidget.h"

UExitHologramComponent::UExitHologramComponent()
{
	SetWidgetSpace(EWidgetSpace::World);
	SetDrawSize(FVector2D(128.f, 128.f));
	SetBlendMode(EWidgetBlendMode::Transparent);
	SetTwoSided(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	SetVisibility(false);
}

void UExitHologramComponent::SetContent(UTexture2D* InIcon, const FLinearColor& InColor)
{
	Icon = InIcon;
	Color = InColor;
	SetVisibility(Icon != nullptr);
	if (Icon && !GetWidgetClass())
	{
		// The widget is made only once there is something to show: exits without a reward icon cost nothing.
		SetWidgetClass(UExitHologramWidget::StaticClass());
		if (HasBegunPlay())
		{
			InitWidget();
		}
	}
	PushContent();
}

void UExitHologramComponent::InitWidget()
{
	Super::InitWidget();
	PushContent();
}

void UExitHologramComponent::PushContent() const
{
	if (UExitHologramWidget* Hologram = Cast<UExitHologramWidget>(GetUserWidgetObject()))
	{
		Hologram->SetContent(Icon, Color);
	}
}
