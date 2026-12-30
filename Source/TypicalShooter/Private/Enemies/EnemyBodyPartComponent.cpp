#include "Enemies/EnemyBodyPartComponent.h"

UEnemyBodyPartComponent::UEnemyBodyPartComponent()
{
	SetIsReplicatedByDefault(true);
	SetCanEverAffectNavigation(false);
}

void UEnemyBodyPartComponent::HandleOwnerDied()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UEnemyBodyPartComponent::NotifyShotBlocked(const FVector& Location)
{
	MulticastShotBlocked(Location);
}

void UEnemyBodyPartComponent::MulticastShotBlocked_Implementation(const FVector_NetQuantize Location)
{
	OnShotBlocked.Broadcast(Location);
}
