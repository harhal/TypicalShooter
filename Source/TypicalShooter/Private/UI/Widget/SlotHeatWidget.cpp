#include "UI/Widget/SlotHeatWidget.h"

#include "Engine/World.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/SlotHeat_Presenter.h"
#include "UI/Slate/SlotHeatBars.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"

void USlotHeatWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	View.Reset();
}

TSharedRef<SWidget> USlotHeatWidget::RebuildWidget()
{
	View = SNew(SSlotHeatBars).FontRole(FontRole).BarSize(UCombatHudSettings::Get().HeatBarSize)
		.Clock([WeakThis = MakeWeakObjectPtr(this)]
		{
			const UWorld* World = WeakThis.IsValid() ? WeakThis->GetWorld() : nullptr;
			return World ? World->GetTimeSeconds() : 0.0;
		});
	if (!Presenter)
	{
		Presenter = NewObject<USlotHeat_Presenter>(this);
	}
	Presenter->SetView(View);
	FollowOwningPawn();

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			View.ToSharedRef()
		];
}

void USlotHeatWidget::HandlePawnChanged(APawn* Pawn)
{
	Presenter->SetModel(FindModel(Pawn, USlotHeat_Model::StaticClass()));
}
