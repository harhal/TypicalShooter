#include "Enemies/Abilities/EnemyRocketsAbility.h"

#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "Enemies/Types/EnemyRocket.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotDamageReceiver.h"

void UEnemyRocketsAbility::Brace()
{
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(GetEnemy()))
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Floor);
	}
}

void UEnemyRocketsAbility::StartVolley()
{
	bVolley = true;
	VolleyStart = GetWorld()->GetTimeSeconds();
}

void UEnemyRocketsAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	Launched = 0;
	VolleySize = RocketsPerPlayer + UEnemyPhasesComponent::Of(&Enemy).ExtraRockets;
	bVolley = false;
}

void UEnemyRocketsAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	Super::TickUse(Enemy, DeltaSeconds);
	const double Passed = GetWorld()->GetTimeSeconds() - VolleyStart;
	while (bVolley && Launched < VolleySize && Passed * VolleySize >= VolleyTime * Launched)
	{
		LaunchAtPlayers(Enemy, Launched == 0);
		++Launched;
	}
}

void UEnemyRocketsAbility::LaunchAtPlayers(AEnemyCharacter& Enemy, const bool bFirst)
{
	const TArray<UActorComponent*> Muzzles = Enemy.GetComponentsByTag(USceneComponent::StaticClass(), FShotAim::GetMuzzleTag());
	const FVector From = Muzzles.IsEmpty() ? Enemy.GetActorLocation() : CastChecked<USceneComponent>(Muzzles[0])->GetComponentLocation();
	for (const APawn* Player : EnemyPrey::FindLiving(*GetWorld()))
	{
		const FVector Offset = bFirst ? FVector::ZeroVector : FMath::VRand().GetSafeNormal2D() * FMath::FRandRange(MinSpread, MaxSpread);
		FVector Spot;
		if (IShotDamageReceiver::FindOnActor(Player) && FindFloor(*Player, Offset, Spot))
		{
			AEnemyRocket::Launch(RocketClass, Enemy, From, Spot);
		}
	}
}

bool UEnemyRocketsAbility::FindFloor(const APawn& Player, const FVector& Offset, FVector& OutSpot) const
{
	const FVector Middle = Player.GetActorLocation();
	const FCollisionObjectQueryParams Level(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyRockets), false, &Player);
	FHitResult Wall;
	// Not through a wall: in front of it.
	const FVector Above = GetWorld()->LineTraceSingleByObjectType(Wall, Middle, Middle + Offset, Level, Params) ? Wall.Location + Wall.ImpactNormal : Middle + Offset;
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Above, Above - FVector(0.0, 0.0, FloorProbe), Level, Params))
	{
		return false;
	}
	OutSpot = Floor.ImpactPoint;
	return true;
}

void UEnemyRocketsAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	bVolley = false;
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(&Enemy))
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Guard);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyRocketsAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (!RocketClass || RocketsPerPlayer <= 0 || FloorProbe <= 0.f)
	{
		Context.AddError(INVTEXT("No rocket is launched: Rocket Class, Rockets Per Player, Floor Probe."));
	}
	if (MaxSpread <= 0.f || MinSpread > MaxSpread)
	{
		Context.AddError(INVTEXT("The rockets all land in one place: Min Spread, Max Spread."));
	}
	if (WindUpTime <= 0.f || RecoverTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the storm: Wind Up Time, Recover Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
