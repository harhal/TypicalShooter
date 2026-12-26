#include "Enemies/Types/EnemyCaster.h"

#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyCaster::AEnemyCaster()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Body = CreateDefaultSubobject<UEnemyBodyStateComponent>(TEXT("Body"));
}

void AEnemyCaster::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Body->Follow(EnemyTags::Ability_Mark);
	}
}
