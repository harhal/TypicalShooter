// AEnemyImpDrone: the active mode's flight in the world (enemy tactics R15) - the pure ImpDroneFlight model fed with the
// floor under the drone and a wall sweep ahead.

#include "Components/CapsuleComponent.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EnemyImpDroneFlightPrivate
{
	/** The floor is looked for this far down. */
	constexpr float FloorProbe = 3000.f;
	/** Without a floor below: the target's feet, this far under its centre. */
	constexpr float TargetFeet = 90.f;
	/** A sideways speed below this does not pick the side to go around a wall. */
	constexpr float SideSpeed = 50.f;

	FCollisionObjectQueryParams Geometry()
	{
		FCollisionObjectQueryParams Objects;
		Objects.AddObjectTypesToQuery(ECC_WorldStatic);
		Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		return Objects;
	}
}

void AEnemyImpDrone::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || IsDead())
	{
		return;
	}
	if (Mode == EImpDroneMode::Active)
	{
		Fly(DeltaSeconds);
	}
	else if (Mode == EImpDroneMode::Dash)
	{
		UpdateDash();
	}
}

void AEnemyImpDrone::Fly(const float DeltaSeconds)
{
	const AActor* Target = AttackTarget.Get();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Target || DeltaSeconds <= 0.f)
	{
		Movement->Velocity = FVector::ZeroVector;
		return;
	}
	ImpDroneFlight::FInput In;
	In.Position = GetActorLocation();
	In.Velocity = Movement->Velocity;
	In.Target = Target->GetActorLocation();
	In.FloorZ = FindFloorZ(*Target);
	In.Time = static_cast<float>(GetWorld()->GetTimeSeconds() - TakeOffTime);
	In.Phase = FlightPhase;
	const FVector Desired = AvoidWalls(ImpDroneFlight::DesiredVelocity(In, Flight));
	Movement->Velocity = ImpDroneFlight::Step(In.Velocity, Desired, Flight.Acceleration, DeltaSeconds);
}

float AEnemyImpDrone::FindFloorZ(const AActor& Target) const
{
	using namespace EnemyImpDroneFlightPrivate;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ImpDroneFloor), false, this);
	FHitResult Hit;
	const FVector From = GetActorLocation();
	if (GetWorld()->LineTraceSingleByObjectType(Hit, From, From - FVector(0.f, 0.f, FloorProbe), Geometry(), Params))
	{
		return Hit.ImpactPoint.Z;
	}
	return Target.GetActorLocation().Z - TargetFeet;
}

FVector AEnemyImpDrone::AvoidWalls(const FVector& Desired) const
{
	using namespace EnemyImpDroneFlightPrivate;
	if (Desired.IsNearlyZero() || Flight.LookAhead <= 0.f)
	{
		return Desired;
	}
	const FVector From = GetActorLocation();
	const FVector To = From + Desired.GetSafeNormal() * Flight.LookAhead;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ImpDroneAvoid), false, this);
	FHitResult Hit;
	const FCollisionShape Shape = FCollisionShape::MakeSphere(GetCapsuleComponent()->GetScaledCapsuleRadius());
	if (!GetWorld()->SweepSingleByObjectType(Hit, From, To, FQuat::Identity, Geometry(), Shape, Params) || Hit.bStartPenetrating)
	{
		return Desired;
	}
	// Go around on the side it already drifts to (stable while it slides along the wall).
	const FVector Side = FVector::CrossProduct(Hit.ImpactNormal, FVector::UpVector).GetSafeNormal();
	const float Drift = FVector::DotProduct(GetCharacterMovement()->Velocity, Side);
	const float Hint = FMath::Abs(Drift) > SideSpeed ? Drift : (FlightPhase < UE_PI ? 1.f : -1.f);
	return ImpDroneFlight::Avoid(Desired, Hit.ImpactNormal, Hint);
}
