#include "Grenade/GrenadeTypes.h"

#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Shooting/ShotDamageReceiver.h"

namespace GrenadeTypesPrivate
{
	/** Distinct actors with a damage receiver whose collision overlaps the sphere, but for what the blast comes from. */
	TArray<AActor*> FindTargets(UWorld& World, const FVector& Center, const float Radius, const AActor* Source)
	{
		TArray<FOverlapResult> Overlaps;
		World.OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
			FCollisionShape::MakeSphere(Radius));
		TArray<AActor*> Targets;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Actor = Overlap.GetActor();
			if (Actor && Actor != Source && IShotDamageReceiver::FindOnActor(Actor))
			{
				Targets.AddUnique(Actor);
			}
		}
		return Targets;
	}

	/** A wall between the centre and Target blocks the explosion (R15). */
	bool IsCovered(UWorld& World, const FVector& Center, const AActor& Target, const AActor* Grenade, FHitResult& OutHit)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GrenadeExplosion), true, Grenade);
		Params.AddIgnoredActor(&Target);
		return World.LineTraceSingleByChannel(OutHit, Center, Target.GetActorLocation(), ECC_Visibility, Params);
	}
}

FGrenadeParams::FGrenadeParams()
{
	Explosion = TInstancedStruct<FGrenadeExplosion>::Make<FRadialDamageExplosion>();
}

float FRadialDamageExplosion::GetShare(const float Distance, const float Radius) const
{
	if (Radius <= 0.f || Distance > Radius)
	{
		return 0.f;
	}
	return FMath::Lerp(1.f, EdgeDamageShare, Distance / Radius);
}

void FRadialDamageExplosion::Explode(const FGrenadeExplosionContext& Context) const
{
	using namespace GrenadeTypesPrivate;
	if (!Context.World)
	{
		return;
	}
	const float Radius = Context.Snapshot.Radius;
	for (AActor* Target : FindTargets(*Context.World, Context.Center, Radius, Context.Grenade))
	{
		const float Share = GetShare(FVector::Dist(Context.Center, Target->GetActorLocation()), Radius);
		FHitResult Hit;
		if (Share <= 0.f || IsCovered(*Context.World, Context.Center, *Target, Context.Grenade, Hit))
		{
			continue;
		}
		FShotDamage Damage = Context.Snapshot.Damage;
		Damage.Scale(Share);
		Hit = FHitResult(Target, nullptr, Target->GetActorLocation(), (Target->GetActorLocation() - Context.Center).GetSafeNormal());
		IShotDamageReceiver::FindOnActor(Target)->ReceiveShotDamage(Damage, Hit);
		if (const FReceiverCurse* Curse = Context.Snapshot.Curse.GetPtr<FReceiverCurse>())
		{
			Curse->OnExplosionHit({ Target, Hit.ImpactNormal, Context.Snapshot.Damage.Instigator.Get() }); // R21
		}
	}
}
