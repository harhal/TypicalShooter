#include "UI/Widget/EnemyBarsWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PlayerOptions/PlayerOptions.h"
#include "ServerClock.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/EnemyBarsSubsystem.h"
#include "UI/CombatHud/EnemyBars_Presenter.h"
#include "UI/Slate/EnemyBarsLayer.h"

void UEnemyBarsWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Bars.Reset();
}

TSharedRef<SWidget> UEnemyBarsWidget::RebuildWidget()
{
	Bars = SNew(SEnemyBars)
		.FindPlace(FFindEnemyBarsPlace::CreateUObject(this, &UEnemyBarsWidget::FindPlace))
		.Now(TAttribute<double>::Create(TAttribute<double>::FGetter::CreateUObject(this, &UEnemyBarsWidget::GetNow)))
		.IsEnabledByPlayer_Lambda([] { return UPlayerOptions::Get().ShowsEnemyBars(); });
	if (!Presenter)
	{
		Presenter = NewObject<UEnemyBars_Presenter>(this);
	}
	Presenter->SetView(Bars);
	Presenter->SetModel(UWorld::GetSubsystem<UEnemyBarsSubsystem>(GetWorld()));
	FollowOwningPawn();
	return Bars.ToSharedRef();
}

double UEnemyBarsWidget::GetNow() const
{
	return ServerClock::Now(GetWorld());
}

TOptional<FEnemyBarsPlace> UEnemyBarsWidget::FindPlace(const AActor& Enemy)
{
	APlayerController* Player = GetOwningPlayer();
	if (!Player || !Player->PlayerCameraManager)
	{
		return {};
	}
	const FEnemyBarsLook& Look = UCombatHudSettings::Get().EnemyBars;
	const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();
	const FVector Top = Enemy.GetActorLocation() + FVector(0.0, 0.0, Enemy.GetSimpleCollisionHalfHeight() + Look.Height);
	FEnemyBarsPlace Place;
	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Player, Top, Place.Position, true)
		|| !Sight.Sees(Eye, Player->GetPawn(), Enemy, GetNow(), Look.SightInterval))
	{
		return {};
	}
	Place.Distance = static_cast<float>(FVector::Dist(Eye, Top));
	return Place;
}
