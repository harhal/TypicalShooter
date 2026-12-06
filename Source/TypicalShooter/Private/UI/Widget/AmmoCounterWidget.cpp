#include "UI/Widget/AmmoCounterWidget.h"

#include "UI/CombatHud/AmmoReserve_Presenter.h"
#include "UI/CombatHud/ReceiverSlots_Presenter.h"
#include "UI/Slate/AmmoReserveCounter.h"
#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

void UAmmoCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ReserveView.Reset();
	SlotsView.Reset();
}

TSharedRef<SWidget> UAmmoCounterWidget::RebuildWidget()
{
	ReserveView = SNew(SAmmoReserveCounter).FontRole(FontRole);
	SlotsView = SNew(SReceiverSlotBars).FontRole(SlotFontRole).BarSize(SlotBarSize);
	if (!ReservePresenter)
	{
		ReservePresenter = NewObject<UAmmoReserve_Presenter>(this);
		SlotsPresenter = NewObject<UReceiverSlots_Presenter>(this);
	}
	ReservePresenter->SetView(ReserveView);
	SlotsPresenter->SetView(SlotsView);
	FollowOwningPawn();

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ReserveView.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[SlotsView.ToSharedRef()]
		];
}

void UAmmoCounterWidget::HandlePawnChanged(APawn* Pawn)
{
	ReservePresenter->SetModel(FindModel(Pawn, UAmmoReserve_Model::StaticClass()));
	SlotsPresenter->SetModel(FindModel(Pawn, UReceiverSlots_Model::StaticClass()));
}
