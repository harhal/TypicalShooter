#include "Grenade/GrenadeProjectile.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectileMovementComponent.h"
#include "TimerManager.h"

AGrenadeProjectile::AGrenadeProjectile()
{
	PrimaryActorTick.bCanEverTick = false; // its flight ends with the fuse, not with the range
	// Bounces off and rolls along surfaces (R13); how much is set in the blueprint.
	Movement->bShouldBounce = true;
	Movement->bRotationFollowsVelocity = false;
}

void AGrenadeProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(FuseTimer, this, &ThisClass::Explode, FMath::Max(Params.FuseTime, KINDA_SMALL_NUMBER));
		Movement->OnProjectileBounce.AddDynamic(this, &ThisClass::OnBounce);
	}
}

void AGrenadeProjectile::ApplyParams()
{
	Super::ApplyParams();
	Movement->MaxSpeed = 0.f; // falls faster than it was thrown
}

void AGrenadeProjectile::OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity)
{
	if (!bStuck && Params.Damage.HasTrait(ShootingTags::Damage_Trait_Sticky) && Hit.GetComponent())
	{
		// Stops bouncing and stays on what it touched, following it until the fuse ends (R22).
		bStuck = true;
		Movement->StopMovementImmediately();
		Movement->Deactivate();
		AttachTo(*Hit.GetComponent());
	}
}

void AGrenadeProjectile::Explode()
{
	GetWorldTimerManager().ClearTimer(FuseTimer);
	ExplodeAt(GetActorLocation());
	Destroy();
}

#if WITH_EDITOR
EDataValidationResult AGrenadeProjectile::IsDataValid(FDataValidationContext& Context) const
{
	if (!Mesh->GetStaticMesh())
	{
		Context.AddError(INVTEXT("The grenade is invisible: Mesh -> Static Mesh."));
	}
	// Not AShotProjectile's: a stuck grenade lives until its fuse ends, without a Stuck Lifetime.
	return CombineDataValidationResults(AActor::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
