#include "Push/HitPush.h"

#include "Push/Push.h"

void FHitPush::Scale(const float Factor)
{
	Push *= Factor;
	Stun *= Factor;
}

void FHitPush::ApplyTo(AActor& Target, const FVector& Direction) const
{
	if (!IsSet())
	{
		return;
	}
	FPush Given;
	Given.Direction = Direction;
	Given.Strength = Push;
	Given.Stun = Stun;
	Given.ApplyTo(Target);
}
