#include "Enemies/Types/EnemyCaster.h"

#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyCaster::AEnemyCaster()
	: Super(FObjectInitializer::Get().SetDefaultSubobjectClass<UEnemyBodyStateComponent>(TEXT("Body")))
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Body = CastChecked<UEnemyBodyStateComponent>(GetBodyHits());
}

void AEnemyCaster::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Body->Follow(EnemyTags::Ability_Mark);
	}
}
