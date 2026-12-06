#include "UI/Widget/HealthCounterWidget.h"

#include "UI/CombatHud/Health_Presenter.h"
#include "UI/Slate/HealthCounter.h"
#include "UI/Style/HudStyle.h"

void UHealthCounterWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Counter.Reset();
}

TSharedRef<SWidget> UHealthCounterWidget::RebuildWidget()
{
	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	Counter = SNew(SHealthCounter).FontRole(FontRole).BarSize(BarSize).BarFrame(BarFrame).PanelBrush(&PanelBrush);
	if (!Presenter)
	{
		Presenter = NewObject<UHealth_Presenter>(this);
	}
	Presenter->SetView(Counter);
	FollowOwningPawn();
	return Counter.ToSharedRef();
}

void UHealthCounterWidget::HandlePawnChanged(APawn* Pawn)
{
	Presenter->SetModel(FindModel(Pawn, UHealth_Model::StaticClass()));
}

TOptional<float> UHealthCounterWidget::GetBarPercent() const
{
	return Counter.IsValid() ? Counter->GetFraction() : 0.f;
}
