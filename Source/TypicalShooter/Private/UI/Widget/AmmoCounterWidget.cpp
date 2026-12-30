#include "UI/Widget/AmmoCounterWidget.h"

#include "Engine/World.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/PowerSources_Presenter.h"
#include "UI/CombatHud/ReceiverSlots_Presenter.h"
#include "UI/CombatHud/SlotHeat_Presenter.h"
#include "UI/Slate/PowerSourceList.h"
#include "UI/Slate/ReceiverSlotBars.h"
#include "UI/Slate/SlotHeatBars.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

void UAmmoCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	SourcesView.Reset();
	SlotsView.Reset();
	HeatView.Reset();
}

TSharedRef<SWidget> UAmmoCounterWidget::RebuildWidget()
{
	SourcesView = SNew(SPowerSourceList).FontRole(FontRole).BarSize(SlotBarSize);
	SlotsView = SNew(SReceiverSlotBars).FontRole(SlotFontRole).BarSize(SlotBarSize);
	HeatView = SNew(SSlotHeatBars).FontRole(SlotFontRole).BarSize(UCombatHudSettings::Get().HeatBarSize)
		.Clock([WeakThis = MakeWeakObjectPtr(this)]
		{
			const UWorld* World = WeakThis.IsValid() ? WeakThis->GetWorld() : nullptr;
			return World ? World->GetTimeSeconds() : 0.0;
		});
	if (!SourcesPresenter)
	{
		SourcesPresenter = NewObject<UPowerSources_Presenter>(this);
		SlotsPresenter = NewObject<UReceiverSlots_Presenter>(this);
		HeatPresenter = NewObject<USlotHeat_Presenter>(this);
	}
	SourcesPresenter->SetView(SourcesView);
	SlotsPresenter->SetView(SlotsView);
	HeatPresenter->SetView(HeatView);
	FollowOwningPawn();

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SourcesView.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[SlotsView.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()[HeatView.ToSharedRef()]
		];
}

void UAmmoCounterWidget::HandlePawnChanged(APawn* Pawn)
{
	SourcesPresenter->SetModel(FindModel(Pawn, UPowerSources_Model::StaticClass()));
	SlotsPresenter->SetModel(FindModel(Pawn, UReceiverSlots_Model::StaticClass()));
	HeatPresenter->SetModel(FindModel(Pawn, USlotHeat_Model::StaticClass()));
}
