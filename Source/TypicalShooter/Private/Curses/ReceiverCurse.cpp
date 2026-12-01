#include "Curses/ReceiverCurse.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

#define LOCTEXT_NAMESPACE "ReceiverCurse"

void FKnockbackCurse::Push(AActor& Target, const FVector& Direction) const
{
	const FVector Flat = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();
	const FVector Launch = Flat * Speed + FVector::UpVector * Lift;
	if (ACharacter* Character = Cast<ACharacter>(&Target))
	{
		Character->LaunchCharacter(Launch, true, true);
		return;
	}
	UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Target.GetRootComponent());
	if (Body && Body->IsSimulatingPhysics())
	{
		Body->AddImpulse(Launch, NAME_None, true);
	}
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

FText FKnockbackCurse::GetDisplayName() const
{
	return LOCTEXT("KnockbackName", "Cursed: Knockback");
}

FText FKnockbackCurse::GetDescription(const EReceiverSlot Type) const
{
	switch (Type)
	{
	case EReceiverSlot::Weapon:  return LOCTEXT("KnockbackWeapon", "Hits push the target away from you.");
	case EReceiverSlot::Grenade: return LOCTEXT("KnockbackGrenade", "The explosion pushes everyone it hits away.");
	case EReceiverSlot::Shield:  return LOCTEXT("KnockbackShield", "Every blocked hit pushes enemies around you away.");
	}
	return FText::GetEmpty();
}

FText FStickyCurse::GetDisplayName() const
{
	return LOCTEXT("StickyName", "Cursed: Sticky");
}

FText FStickyCurse::GetDescription(const EReceiverSlot Type) const
{
	switch (Type)
	{
	case EReceiverSlot::Weapon:  return LOCTEXT("StickyWeapon", "Shots stick into the first thing they hit: no piercing.");
	case EReceiverSlot::Grenade: return LOCTEXT("StickyGrenade", "Grenades stick to the first thing they touch and explode there.");
	default:                     return FText::GetEmpty();
	}
}

bool ReceiverCurse::IsSticky(const TInstancedStruct<FReceiverCurse>& Curse)
{
	const FReceiverCurse* Ptr = Curse.GetPtr<FReceiverCurse>();
	return Ptr && Ptr->IsSticky();
}

#undef LOCTEXT_NAMESPACE
