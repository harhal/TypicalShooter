#include "Grenade/GrenadeProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShotCollision.h"
#include "TimerManager.h"

AGrenadeProjectile::AGrenadeProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicatingMovement(true);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	ShotCollision::Apply(*Collision);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Bounces off and rolls along surfaces (R13); how much is set in the blueprint.
	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->bShouldBounce = true;
	Movement->ProjectileGravityScale = 1.f;
	Movement->InitialSpeed = 0.f;
	Movement->MaxSpeed = 0.f;
	// Throw() sets a world velocity; by default it would be turned again by the spawn rotation (wrong once the thrower turns).
	Movement->bInitialVelocityInLocalSpace = false;
}

AGrenadeProjectile* AGrenadeProjectile::Throw(UWorld* World, const FVector& Location, const FVector& Velocity,
	const FGrenadeSnapshot& Snapshot, AActor* Thrower, const TSubclassOf<AGrenadeProjectile> Class)
{
	if (!World || !Class)
	{
		return nullptr;
	}
	const FTransform Transform(Velocity.Rotation(), Location);
	AGrenadeProjectile* Grenade = World->SpawnActorDeferred<AGrenadeProjectile>(Class, Transform,
		Thrower, Cast<APawn>(Thrower), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Grenade)
	{
		return nullptr;
	}
	Grenade->Snapshot = Snapshot;
	if (!Grenade->Snapshot.Damage.Instigator.IsValid())
	{
		Grenade->Snapshot.Damage.Instigator = Thrower;
	}
	Grenade->Movement->Velocity = Velocity;
	if (Thrower)
	{
		Grenade->Collision->IgnoreActorWhenMoving(Thrower, true);
	}
	Grenade->FinishSpawning(Transform);
	return Grenade;
}

void AGrenadeProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(FuseTimer, this, &ThisClass::Explode, FMath::Max(Snapshot.FuseTime, KINDA_SMALL_NUMBER));
		Movement->OnProjectileBounce.AddDynamic(this, &ThisClass::OnBounce);
	}
}

void AGrenadeProjectile::OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity)
{
	if (!bStuck && ReceiverCurse::IsSticky(Snapshot.Curse) && Hit.GetComponent())
	{
		StickTo(*Hit.GetComponent());
	}
}

void AGrenadeProjectile::StickTo(USceneComponent& Parent)
{
	// Stops bouncing and stays on what it touched, following it until the fuse ends (R22).
	bStuck = true;
	Movement->StopMovementImmediately();
	Movement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToComponent(&Parent, FAttachmentTransformRules::KeepWorldTransform);
}

void AGrenadeProjectile::Explode()
{
	GetWorldTimerManager().ClearTimer(FuseTimer);
	if (const FGrenadeExplosion* Behavior = Snapshot.Explosion.GetPtr<FGrenadeExplosion>())
	{
		Behavior->Explode({ GetWorld(), GetActorLocation(), Snapshot, this });
	}
	Destroy();
}

#if WITH_EDITOR
EDataValidationResult AGrenadeProjectile::IsDataValid(FDataValidationContext& Context) const
{
	if (!Mesh->GetStaticMesh())
	{
		Context.AddError(INVTEXT("The grenade is invisible: Mesh -> Static Mesh."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
