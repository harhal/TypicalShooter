#include "Shooting/ShotExplosion.h"

#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamageReceiver.h"

namespace ShotExplosionPrivate
{
	/** Distinct actors with a damage receiver whose collision overlaps the sphere, never the Source of the explosion; the one who
	 *  shot only if the damage says so. */
	TArray<AActor*> FindTargets(UWorld& World, const FVector& Center, const float Radius, const FShotDamage& Damage, const AActor* Source)
	{
		TArray<FOverlapResult> Overlaps;
		World.OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
			FCollisionShape::MakeSphere(Radius));
		const AActor* Spared = Damage.HasTrait(ShootingTags::Damage_Trait_HurtsShooter) ? nullptr : Damage.Instigator.Get();
		TArray<AActor*> Targets;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Actor = Overlap.GetActor();
			if (Actor && Actor != Spared && Actor != Source && IShotDamageReceiver::FindOnActor(Actor))
			{
				Targets.AddUnique(Actor);
			}
		}
		return Targets;
	}

	/** A wall between the centre and Target blocks the explosion (R15). */
	bool IsCovered(UWorld& World, const FVector& Center, const AActor& Target, const AActor* Source)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(ShotExplosion), true, Source);
		Params.AddIgnoredActor(&Target);
		FHitResult Hit;
		return World.LineTraceSingleByChannel(Hit, Center, Target.GetActorLocation(), ECC_Visibility, Params);
	}
}

float FRadialDamageExplosion::GetShare(const float Distance, const float Radius) const
{
	if (Radius <= 0.f || Distance > Radius)
	{
		return 0.f;
	}
	return FMath::Lerp(1.f, EdgeDamageShare, Distance / Radius);
}

TArray<AActor*> FRadialDamageExplosion::Explode(const FShotExplosionContext& Context) const
{
	using namespace ShotExplosionPrivate;
	const float Radius = Context.Explosion.Radius;
	TArray<AActor*> Killed;
	for (AActor* Target : FindTargets(Context.World, Context.Center, Radius, Context.Explosion.Damage, Context.Source))
	{
		const float Share = GetShare(FVector::Dist(Context.Center, Target->GetActorLocation()), Radius);
		if (Share <= 0.f || IsCovered(Context.World, Context.Center, *Target, Context.Source))
		{
			continue;
		}
		FShotDamage Damage = Context.Explosion.Damage;
		Damage.Scale(Share);
		const FHitResult Hit(Target, nullptr, Target->GetActorLocation(), (Target->GetActorLocation() - Context.Center).GetSafeNormal());
		if (IShotDamageReceiver::DealDamage(Target, Damage, Hit))
		{
			Killed.Add(Target);
		}
		FHitPush Push = Context.Explosion.Push;
		Push.Scale(Share);
		Push.ApplyTo(*Target, Hit.ImpactNormal);
		if (Context.Curse)
		{
			Context.Curse->OnExplosionHit({ Target, Hit.ImpactNormal, Damage.Instigator.Get() }); // R21
		}
	}
	return Killed;
}

TArray<AActor*> FShotExplosion::Explode(UWorld& World, const FVector& Center, const FCurseBehavior* Curse, const AActor* Source) const
{
	return CanExplode() ? Behavior.Get().Explode({ World, Center, *this, Curse, Source }) : TArray<AActor*>();
}
