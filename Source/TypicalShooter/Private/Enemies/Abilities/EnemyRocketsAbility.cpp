#include "Enemies/Abilities/EnemyRocketsAbility.h"

#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "Enemies/Types/EnemyRocket.h"
#include "Engine/World.h"
#include "HhGridFunctions.h"
#include "GameFramework/Pawn.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShotAim.h"

void UEnemyRocketsAbility::Brace()
{
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(GetEnemy()))
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Floor);
		Centaur->SetAct(EEnemyCentaurAct::Brace, WindUpTime);
	}
}

TArray<FVector2D> EnemyRocketZone::MakeSpots(const int32 Rings, const float CellRadius)
{
	TArray<FVector2D> Spots;
	const int32 Count = UHhGridFunctions::GetHexSpiralLength(Rings);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Spots.Add(UHhGridFunctions::HexAxialCoordToPoint(UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index), CellRadius));
	}
	return Spots;
}

void UEnemyRocketsAbility::StartVolley()
{
	HoldFacing(true);
	AEnemyCharacter* Enemy = GetEnemy();
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(Enemy))
	{
		Centaur->SetAct(EEnemyCentaurAct::Salvo, VolleyTime);
	}
	const APawn* Middle = Enemy ? FindMiddle() : nullptr;
	if (!Middle)
	{
		return;
	}
	const TArray<UActorComponent*> Muzzles = Enemy->GetComponentsByTag(USceneComponent::StaticClass(), FShotAim::GetMuzzleTag());
	const FVector From = Muzzles.IsEmpty() ? Enemy->GetActorLocation() : CastChecked<USceneComponent>(Muzzles[0])->GetComponentLocation();
	const TArray<FVector2D> Spots = EnemyRocketZone::MakeSpots(ZoneRings + UEnemyPhasesComponent::Of(Enemy).ExtraRocketRings, CellRadius);
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		FVector Spot;
		if (FindFloor(From, Middle->GetActorLocation(), Spots[Index], Spot))
		{
			AEnemyRocket::Launch(RocketClass, *Enemy, From, Spot, VolleyTime * Index / Spots.Num(), LandingDelay + FMath::FRandRange(0.f, LandingSpread));
		}
	}
}

const APawn* UEnemyRocketsAbility::FindMiddle() const
{
	const TArray<APawn*> Living = EnemyPrey::FindLiving(*GetWorld());
	const int32 Found = Living.IndexOfByPredicate([this](const APawn* Player) { return Player == GetTarget(); });
	return Living.IsEmpty() ? nullptr : Living[FMath::Max(0, Found)];
}

bool UEnemyRocketsAbility::FindFloor(const FVector& Muzzle, const FVector& Middle, const FVector2D& Offset, FVector& OutSpot) const
{
	const FVector Above = Middle + FVector(Offset, 0.0);
	const FCollisionObjectQueryParams Level(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyRockets), false);
	const auto IsHidden = [&](const FVector& Eye) { return GetWorld()->LineTraceTestByObjectType(Eye, Above, Level, Params); };
	// A pillar hides it from one of them, a wall of the arena from both.
	if (IsHidden(Middle) && IsHidden(Muzzle))
	{
		return false;
	}
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Above, Above - FVector(0.0, 0.0, FloorProbe), Level, Params) || Floor.bStartPenetrating)
	{
		return false;
	}
	OutSpot = Floor.ImpactPoint;
	return true;
}

void UEnemyRocketsAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(&Enemy))
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Guard);
		Centaur->SetAct(EEnemyCentaurAct::None);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyRocketsAbility::IsDataValid(FDataValidationContext& Context) const
{
	const AEnemyRocket* Rocket = RocketClass ? RocketClass->GetDefaultObject<AEnemyRocket>() : nullptr;
	if (!Rocket || CellRadius <= 0.f || FloorProbe <= 0.f)
	{
		Context.AddError(INVTEXT("No rocket is launched: Rocket Class, Cell Radius, Floor Probe."));
	}
	else if (LandingDelay < VolleyTime + Rocket->RiseTime + Rocket->FallTime)
	{
		Context.AddError(INVTEXT("The last rocket lands before it flew up: Landing Delay, Volley Time, the rocket's Rise Time and Fall Time."));
	}
	if (WindUpTime <= 0.f || RecoverTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the storm: Wind Up Time, Recover Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
