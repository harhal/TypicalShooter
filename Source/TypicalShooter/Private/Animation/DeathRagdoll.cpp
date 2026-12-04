#include "Animation/DeathRagdoll.h"

#include "Engine/HitResult.h"

FVector DeathRagdoll::PushDirection(const FHitResult& Hit)
{
	const FVector Travel = (Hit.TraceEnd - Hit.TraceStart).GetSafeNormal();
	return Travel.IsZero() ? Hit.ImpactNormal.GetSafeNormal() : Travel;
}
