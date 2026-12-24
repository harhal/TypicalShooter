#include "LevelGen/Rooms/LevelPawnZone.h"

#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"

void LevelPawnZone::SetUp(UShapeComponent& Zone)
{
	Zone.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone.SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone.SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Zone.SetCanEverAffectNavigation(false);
}

bool LevelPawnZone::Contains(const USphereComponent& Zone, const AActor& Actor)
{
	return FVector::DistSquared(Actor.GetActorLocation(), Zone.GetComponentLocation()) <= FMath::Square(Zone.GetScaledSphereRadius());
}

bool LevelPawnZone::Touches(const UBoxComponent& Zone, const AActor& Actor)
{
	const FTransform Frame(Zone.GetComponentQuat(), Zone.GetComponentLocation());
	const FVector Offset = Frame.InverseTransformPositionNoScale(Actor.GetActorLocation()).GetAbs();
	const float Radius = Actor.GetSimpleCollisionRadius();
	const FVector Reach = Zone.GetScaledBoxExtent() + FVector(Radius, Radius, Actor.GetSimpleCollisionHalfHeight());
	return Actor.GetActorEnableCollision() && Offset.X < Reach.X && Offset.Y < Reach.Y && Offset.Z < Reach.Z;
}
