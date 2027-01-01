#include "UI/Widget/BossHealthWidget.h"

#include "Engine/World.h"
#include "ServerClock.h"
#include "UI/CombatHud/BossHealth_Presenter.h"
#include "UI/CombatHud/BossStatusSubsystem.h"
#include "UI/Slate/BossHealthBar.h"
#include "UI/Style/HudStyle.h"

void UBossHealthWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Bar.Reset();
}

TSharedRef<SWidget> UBossHealthWidget::RebuildWidget()
{
	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	Bar = SNew(SBossHealthBar)
		.PanelBrush(&PanelBrush)
		.Now(TAttribute<double>::CreateWeakLambda(this, [this] { return ServerClock::Now(GetWorld()); }));
	if (!Presenter)
	{
		Presenter = NewObject<UBossHealth_Presenter>(this);
	}
	Presenter->SetView(Bar);
	Presenter->SetModel(UWorld::GetSubsystem<UBossStatusSubsystem>(GetWorld()));
	FollowOwningPawn();
	return Bar.ToSharedRef();
}
