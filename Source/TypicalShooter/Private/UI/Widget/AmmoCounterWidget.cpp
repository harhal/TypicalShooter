#include "UI/Widget/AmmoCounterWidget.h"

#include "UI/CombatHud/PowerSources_Presenter.h"
#include "UI/CombatHud/ReceiverSlots_Presenter.h"
#include "UI/Slate/PowerSourceList.h"
#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

void UAmmoCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	SourcesView.Reset();
	SlotsView.Reset();
}

TSharedRef<SWidget> UAmmoCounterWidget::RebuildWidget()
{
	SourcesView = SNew(SPowerSourceList).FontRole(FontRole).BarSize(SlotBarSize);
	SlotsView = SNew(SReceiverSlotBars).FontRole(SlotFontRole).BarSize(SlotBarSize);
	if (!SourcesPresenter)
	{
		SourcesPresenter = NewObject<UPowerSources_Presenter>(this);
		SlotsPresenter = NewObject<UReceiverSlots_Presenter>(this);
	}
	SourcesPresenter->SetView(SourcesView);
	SlotsPresenter->SetView(SlotsView);
	FollowOwningPawn();

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SourcesView.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[SlotsView.ToSharedRef()]
		];
}

void UAmmoCounterWidget::HandlePawnChanged(APawn* Pawn)
{
	SourcesPresenter->SetModel(FindModel(Pawn, UPowerSources_Model::StaticClass()));
	SlotsPresenter->SetModel(FindModel(Pawn, UReceiverSlots_Model::StaticClass()));
}
