#include "UI/Widget/KeyCardWidget.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/KeyCardStatusSubsystem.h"
#include "UI/CombatHud/KeyCard_Presenter.h"
#include "UI/Slate/KeyCardIcon.h"
#include "UI/Style/HudStyle.h"

void UKeyCardWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Icon.Reset();
}

TSharedRef<SWidget> UKeyCardWidget::RebuildWidget()
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	PanelBrush = HudStyle::FrameBrush(EHudColor::Frame);
	IconBrush.SetResourceObject(Settings.KeyCardIcon.LoadSynchronous());
	IconBrush.ImageSize = FVector2D(Settings.KeyCardIconSize);
	IconBrush.TintColor = HudStyle::Color(Settings.KeyCardIconColor);
	Icon = SNew(SKeyCardIcon).PanelBrush(&PanelBrush).IconBrush(&IconBrush);
	if (!Presenter)
	{
		Presenter = NewObject<UKeyCard_Presenter>(this);
	}
	Presenter->SetView(Icon);
	Presenter->SetModel(UWorld::GetSubsystem<UKeyCardStatusSubsystem>(GetWorld()));
	FollowOwningPawn();
	return Icon.ToSharedRef();
}
