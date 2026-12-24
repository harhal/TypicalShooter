#include "LevelGen/Rooms/LevelElevatorCab.h"

#include "GameFramework/GameStateBase.h"
#include "Hex/HexFaces.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"

ALevelElevatorCab::ALevelElevatorCab()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelElevatorCab::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelElevatorCab, DoorFace);
	DOREPLIFETIME(ALevelElevatorCab, RideFrom);
	DOREPLIFETIME(ALevelElevatorCab, RideTo);
	DOREPLIFETIME(ALevelElevatorCab, RideStartTime);
}

void ALevelElevatorCab::StartRide(const float From, const float To)
{
	RideFrom = From;
	RideTo = To;
	RideStartTime = GetTime();
	UpdateRide();
	ForceNetUpdate();
}

void ALevelElevatorCab::RestAt(const float Height)
{
	RideFrom = Height;
	RideTo = Height;
	RideStartTime = -1.;
	UpdateRide();
	ForceNetUpdate();
}

float ALevelElevatorCab::GetRideDuration() const
{
	return FMath::Max(Speed > 0.f ? FMath::Abs(RideTo - RideFrom) / Speed : 0.f, MinRideDuration);
}

float ALevelElevatorCab::GetRideOffset() const
{
	if (RideStartTime < 0.)
	{
		return RideTo;
	}
	if (!IsRiding())
	{
		return RideTo;
	}
	const float Alpha = static_cast<float>((GetTime() - RideStartTime) / GetRideDuration());
	return FMath::Lerp(RideFrom, RideTo, FMath::SmoothStep(0.f, 1.f, Alpha));
}

bool ALevelElevatorCab::IsRiding() const
{
	return RideStartTime >= 0. && GetTime() - RideStartTime < GetRideDuration();
}

float ALevelElevatorCab::GetShaftScroll(const float Spacing) const
{
	return Spacing > 0.f ? FMath::Fmod(FMath::Fmod(-GetRideOffset(), Spacing) + Spacing, Spacing) : 0.f;
}

FRotator ALevelElevatorCab::GetDoorRotation() const
{
	return HasDoor() ? FRotator(0.f, HexFaces::StepDegrees * DoorFace, 0.f) : FRotator::ZeroRotator;
}

void ALevelElevatorCab::BeginPlay()
{
	Super::BeginPlay();
	OnDoorFaceChanged();
	bToldRiding = IsRiding();
	OnRideChanged(bToldRiding, true);
}

void ALevelElevatorCab::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRide();
}

void ALevelElevatorCab::OnRep_DoorFace()
{
	// Before BeginPlay: that tells it.
	if (HasActorBegunPlay())
	{
		OnDoorFaceChanged();
	}
}

double ALevelElevatorCab::GetTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

void ALevelElevatorCab::UpdateRide()
{
	const bool bRiding = IsRiding();
	if (HasActorBegunPlay() && bRiding != bToldRiding)
	{
		bToldRiding = bRiding;
		OnRideChanged(bRiding, false);
	}
}

void ALevelElevatorCab::OnRideChanged_Implementation(bool bNowRiding, bool bInstant)
{
}

void ALevelElevatorCab::OnDoorFaceChanged_Implementation()
{
}

#if WITH_EDITOR
EDataValidationResult ALevelElevatorCab::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (Speed <= 0.f || MinRideDuration <= 0.f)
	{
		Context.AddError(INVTEXT("An elevator cab needs its Speed and MinRideDuration: the next level is built during a ride."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
