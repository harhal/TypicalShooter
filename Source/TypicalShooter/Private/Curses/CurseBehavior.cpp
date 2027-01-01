#include "Curses/CurseBehavior.h"

#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Push/Push.h"

void FKnockbackCurse::Push(AActor& Target, const FVector& Direction) const
{
	FPush Given;
	Given.Direction = Direction;
	Given.Strength = Speed;
	Given.Lift = Lift;
	Given.ApplyTo(Target);
}

void FKnockbackCurse::OnProjectileHit(const FCurseHit& Hit) const
{
	if (Hit.Target)
	{
		Push(*Hit.Target, Hit.Direction);
	}
}

void FKnockbackCurse::OnExplosionHit(const FCurseHit& Hit) const
{
	if (Hit.Target)
	{
		Push(*Hit.Target, Hit.Direction);
	}
}

void FKnockbackCurse::OnShieldBlock(AActor& Owner) const
{
	UWorld* World = Owner.GetWorld();
	if (!World)
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Owner.GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(ShieldRadius));
	TSet<AActor*> Pushed;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Other = Overlap.GetActor();
		if (Other && Other != &Owner && Cast<APawn>(Other) && !Pushed.Contains(Other))
		{
			Pushed.Add(Other);
			Push(*Other, Other->GetActorLocation() - Owner.GetActorLocation());
		}
	}
}
