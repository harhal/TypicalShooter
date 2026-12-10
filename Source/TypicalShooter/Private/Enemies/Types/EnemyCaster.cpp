#include "Enemies/Types/EnemyCaster.h"

#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "TypicalShooter.h"

namespace EnemyCasterTuning
{
	/** The floor under the player is looked for this far down; without one, the player's feet. */
	constexpr float FloorProbe = 1000.f;
	constexpr float TargetFeet = 90.f;
}

AEnemyCaster::AEnemyCaster()
{
	GetLook()->Look = EnemyLooks::Caster();
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	ZoneClass = AEnemyHazardZone::StaticClass();
	AttackAbility = nullptr; // it casts, it does not shoot
	AttackStats.Reset();
}

bool AEnemyCaster::CanAttack(const AActor* Target) const
{
	if (!Target || IsDead() || FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > CastRange)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CasterSight), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetPawnViewLocation(), Target->GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == Target;
}

void AEnemyCaster::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	if (!bCasting && bMayAttack && Target && GetWorld()->GetTimeSeconds() >= NextCastTime && CanAttack(Target))
	{
		StartCast(*Target);
	}
}

void AEnemyCaster::StopAttack()
{
	if (!bCasting)
	{
		return;
	}
	bCasting = false;
	Telegraph->Cancel();
	if (AEnemyHazardZone* Pending = Zone.Get())
	{
		Pending->Destroy(); // the mark is called off before it burns
	}
	NextCastTime = GetWorld()->GetTimeSeconds() + CastCooldown;
}

void AEnemyCaster::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemyCaster::HandleTelegraphFinished);
	}
}

void AEnemyCaster::StartCast(const AActor& Target)
{
	const FVector Spot = FindFloorUnder(Target);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	AEnemyHazardZone* NewZone = GetWorld()->SpawnActor<AEnemyHazardZone>(ZoneClass ? *ZoneClass : AEnemyHazardZone::StaticClass(),
		Spot, FRotator::ZeroRotator, Params);
	if (!NewZone)
	{
		return;
	}
	const float Damage = ZoneDamagePerSecond * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel());
	NewZone->Arm(ZoneRadius, MarkDelay, ZoneTime, Damage, this);
	Zone = NewZone;
	bCasting = true;
	GetCharacterMovement()->StopMovementImmediately();
	Telegraph->Start(EEnemyTelegraphKind::Mark, MarkDelay, Spot, const_cast<AActor*>(&Target));
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: caster marks %s"), *GetName(), *Spot.ToCompactString());
}

void AEnemyCaster::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::Mark && bCasting)
	{
		bCasting = false; // the mark burns on its own now
		NextCastTime = GetWorld()->GetTimeSeconds() + CastCooldown;
	}
}

FVector AEnemyCaster::FindFloorUnder(const AActor& Target) const
{
	using namespace EnemyCasterTuning;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CasterFloor), false, &Target);
	FHitResult Hit;
	const FVector From = Target.GetActorLocation();
	if (GetWorld()->LineTraceSingleByObjectType(Hit, From, From - FVector(0.f, 0.f, FloorProbe), Objects, Params))
	{
		return Hit.ImpactPoint;
	}
	return From - FVector(0.f, 0.f, TargetFeet);
}
