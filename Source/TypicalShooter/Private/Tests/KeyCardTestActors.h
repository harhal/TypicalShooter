// A key card for the tests that records what it told its blueprint, and a boss who wears one.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/KeyCardMountComponent.h"
#include "LevelGen/LevelKeyCard.h"
#include "Tests/TestEnemies.h"
#include "KeyCardTestActors.generated.h"

UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class AKeyCardTestCard : public ALevelKeyCard
{
	GENERATED_BODY()

public:
	AKeyCardTestCard()
	{
		DisplayName = INVTEXT("Key card");
		FallTime = 0.5f;
		FallArc = 50.f;
		Landing = MakeLanding();
	}

	static FKeyCardLandingSettings MakeLanding()
	{
		FKeyCardLandingSettings Landing;
		Landing.Room = 40.f;
		Landing.StepHeight = 20.f;
		Landing.FloorReach = 500.f;
		Landing.ClearOfRemains = 90.f;
		Landing.CircleStep = 100.f;
		Landing.Circles = 5;
		Landing.PlacesPerCircle = 12;
		return Landing;
	}

	struct FTold
	{
		ELevelKeyCardState State = ELevelKeyCardState::OnBoss;
		bool bInstant = false;
		bool operator==(const FTold& Other) const = default;
	};
	TArray<FTold> Told;

	virtual void OnCardStateChanged_Implementation(const ELevelKeyCardState NewState, const bool bInstant) override
	{
		Super::OnCardStateChanged_Implementation(NewState, bInstant);
		Told.Add({NewState, bInstant});
	}
};

/** A shooter with the card's mount on his chest; the card comes off half a second after his death. */
UCLASS(NotBlueprintable, HideDropdown)
class AKeyCardTestBoss : public ATestEnemy
{
	GENERATED_BODY()

public:
	AKeyCardTestBoss(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
	{
		DeathLifeSpan = 3.f;
		Mount = CreateDefaultSubobject<UKeyCardMountComponent>(TEXT("KeyCardMount"));
		Mount->SetupAttachment(RootComponent);
		Mount->SetRelativeLocation(FVector(40.0, 0.0, 40.0));
		Mount->ComesOffAfter = 0.5f;
		Mount->FallsTo = FVector2D(150.0, 0.0);
	}

	UPROPERTY()
	TObjectPtr<UKeyCardMountComponent> Mount;
};
