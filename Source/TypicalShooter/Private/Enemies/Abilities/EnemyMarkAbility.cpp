#include "Enemies/Abilities/EnemyMarkAbility.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"

FVector UEnemyMarkAbility::PlaceMark()
{
	AEnemyCharacter* Enemy = GetEnemy();
	const AActor* Marked = GetTarget();
	if (!Enemy || !Marked || !ZoneClass)
	{
		return FVector::ZeroVector;
	}
	const FVector Spot = FindFloorUnder(*Marked);
	FActorSpawnParameters Params;
	Params.Owner = Enemy;
	Params.Instigator = Enemy;
	if (AEnemyHazardZone* NewZone = Enemy->GetWorld()->SpawnActor<AEnemyHazardZone>(ZoneClass, Spot, FRotator::ZeroRotator, Params))
	{
		const float Damage = ZoneDamagePerSecond * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy->GetEnemyLevel());
		NewZone->Arm(ZoneRadius, MarkDelay, ZoneTime, Damage, Enemy);
		Zone = NewZone;
	}
	return Spot;
}

FVector UEnemyMarkAbility::FindFloorUnder(const AActor& Marked) const
{
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyMarkFloor), false, &Marked);
	FHitResult Hit;
	const FVector From = Marked.GetActorLocation();
	if (Marked.GetWorld()->LineTraceSingleByObjectType(Hit, From, From - FVector(0.f, 0.f, FloorProbe), Objects, Params))
	{
		return Hit.ImpactPoint;
	}
	return From - FVector(0.f, 0.f, Marked.GetSimpleCollisionHalfHeight());
}

void UEnemyMarkAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	AEnemyHazardZone* Pending = Zone.Get();
	if (bBroken && Pending)
	{
		Pending->Destroy(); // called off before it burns; otherwise it burns on its own now
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyMarkAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (!ZoneClass || ZoneRadius <= 0.f || ZoneTime <= 0.f || ZoneDamagePerSecond <= 0.f)
	{
		Context.AddError(INVTEXT("The mark never burns: Zone Class, Zone Radius, Zone Time, Zone Damage Per Second."));
	}
	if (MarkDelay <= 0.f)
	{
		Context.AddError(INVTEXT("There is no time to step out: Mark Delay."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
