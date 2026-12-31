#include "UI/Widget/GridMapWidget.h"

#include "Engine/World.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/GridMap_Presenter.h"
#include "UI/Slate/GridMap.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void UGridMapWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	View.Reset();
}

EVisibility UGridMapWidget::GetStatusVisibility() const
{
	return View && View->GetMap().bPlasmed ? EVisibility::HitTestInvisible : EVisibility::Hidden; // keeps its place
}

TSharedRef<SWidget> UGridMapWidget::RebuildWidget()
{
	View = SNew(SGridMap)
		.Clock([WeakThis = MakeWeakObjectPtr(this)]
		{
			const UWorld* World = WeakThis.IsValid() ? WeakThis->GetWorld() : nullptr;
			return World ? World->GetTimeSeconds() : 0.0;
		});
	if (!Presenter)
	{
		Presenter = NewObject<UGridMap_Presenter>(this);
	}
	Presenter->SetView(View);
	FollowOwningPawn();

	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				View.ToSharedRef()
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Line), 0.f, 0.f)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(FontRole))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Danger))
				.Text(UCombatHudSettings::Get().PlasmedText)
				.Visibility_UObject(this, &UGridMapWidget::GetStatusVisibility)
			]
		];
}

void UGridMapWidget::HandlePawnChanged(APawn* Pawn)
{
	Presenter->SetModel(FindModel(Pawn, UGridMap_Model::StaticClass()));
}
