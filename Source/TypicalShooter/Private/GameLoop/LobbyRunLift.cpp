#include "GameLoop/LobbyRunLift.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopSettings.h"
#include "Run/RunTravel.h"
#include "TypicalShooter.h"
#include "UObject/ConstructorHelpers.h"

ALobbyRunLift::ALobbyRunLift()
{
	PrimaryActorTick.bCanEverTick = true;
	Cab = CreateDefaultSubobject<UBoxComponent>(TEXT("Cab"));
	RootComponent = Cab;
	Cab->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Cab->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Floor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));
	Floor->SetupAttachment(Cab);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Floor->SetStaticMesh(Cube.Object);
	}
	// The engine cube is 100 units: a 4 x 4 m plate under the cab.
	Floor->SetRelativeLocation(FVector(0.f, 0.f, -150.f));
	Floor->SetRelativeScale3D(FVector(4.f, 4.f, 0.1f));
}

bool ALobbyRunLift::IsInside(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	const FVector Local = Cab->GetComponentTransform().InverseTransformPosition(Actor->GetActorLocation());
	return FBox(-Cab->GetUnscaledBoxExtent(), Cab->GetUnscaledBoxExtent()).IsInside(Local);
}

bool ALobbyRunLift::AreAllPlayersInside() const
{
	int32 Players = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (!Controller)
		{
			continue;
		}
		if (!IsInside(Controller->GetPawn()))
		{
			return false;
		}
		++Players;
	}
	return Players > 0;
}

void ALobbyRunLift::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || bDeparted)
	{
		return;
	}
	if (!AreAllPlayersInside())
	{
		if (bDeparting)
		{
			UE_LOG(LogTypicalShooter, Log, TEXT("%s: a player stepped out, waiting"), *GetName());
		}
		bDeparting = false;
		return;
	}
	if (!bDeparting)
	{
		bDeparting = true;
		DepartTimeLeft = DepartDelay;
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: every player is inside, departing in %.1f s"), *GetName(), DepartDelay);
	}
	DepartTimeLeft -= DeltaSeconds;
	if (DepartTimeLeft <= 0.f)
	{
		Depart();
	}
}

void ALobbyRunLift::Depart()
{
	const FString Map = GetDefault<UGameLoopSettings>()->GetRunMapURL();
	if (Map.IsEmpty())
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: no RunMap in Project Settings -> Game -> Game Loop, the lift stays"), *GetName());
		bDeparting = false;
		bDeparted = true;
		return;
	}
	bDeparted = true;
	const int32 RunSeed = FMath::RandRange(1, MAX_int32 - 1);
	const FString URL = RunTravel::MakeRunURL(Map, RunSeed);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: starting a run, travel to %s"), *GetName(), *URL);
	if (TravelOverride)
	{
		TravelOverride(URL);
	}
	else
	{
		GetWorld()->ServerTravel(URL);
	}
}
