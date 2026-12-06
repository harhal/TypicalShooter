#include "UI/Widget/AmmoCounterWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/AmmoDisplay.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "AmmoCounterWidget"

void UAmmoCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Text.Reset();
}

TSharedRef<SWidget> UAmmoCounterWidget::RebuildWidget()
{
	Text = SNew(STextBlock)
		.Font(HudStyle::Font(FontRole))
		.ColorAndOpacity(HudStyle::Color(EHudColor::Player))
		.ShadowOffset(FVector2D(1.f, 1.f))
		.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UAmmoCounterWidget::GetText)));
	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	BarStyle.Init();
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[BuildSlotRow(EReceiverSlot::Grenade, LOCTEXT("Grenade", "GRENADE"))]
			+ SVerticalBox::Slot().AutoHeight()[BuildSlotRow(EReceiverSlot::Shield, LOCTEXT("Shield", "SHIELD"))]
		];
}

TSharedRef<SWidget> UAmmoCounterWidget::BuildSlotRow(const EReceiverSlot ReceiverSlot, const FText& Label)
{
	const TWeakObjectPtr<UAmmoCounterWidget> WeakThis(this);
	auto Status = [WeakThis, ReceiverSlot]() { return WeakThis.IsValid() ? WeakThis->GetSlotStatus(ReceiverSlot) : FReceiverSlotStatus(); };
	return SNew(SHorizontalBox)
		.Visibility_Lambda([Status]() { return Status().State == EReceiverSlotState::Hidden ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 2.f, 6.f, 2.f)
		[
			SNew(SBox)
			.MinDesiredWidth(56.f)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(SlotFontRole))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
				.Text(Label)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			HudBar::Make(BarStyle, SlotBarSize, 2.f,
				TAttribute<TOptional<float>>::CreateLambda([Status]() { return TOptional<float>(Status().Fraction); }),
				TAttribute<FSlateColor>::CreateLambda([Status]() { return FSlateColor(HudColors::ForReceiverSlot(Status().State)); }))
		];
}

FReceiverSlotStatus UAmmoCounterWidget::GetSlotStatus(const EReceiverSlot ReceiverSlot) const
{
	const APlayerController* Player = GetOwningPlayer();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	return Pawn ? ReceiverStatusDisplay::GetStatus(*Pawn, ReceiverSlot) : FReceiverSlotStatus();
}

FText UAmmoCounterWidget::GetText() const
{
	const APlayerController* Player = GetOwningPlayer();
	const UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Player ? Player->GetPawn() : nullptr);
	return Asc ? AmmoDisplay::GetReserveText(*Asc) : FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
