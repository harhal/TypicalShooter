#include "Enemies/Types/EnemySummoner.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemySummoner::AEnemySummoner()
	: Super(FObjectInitializer::Get().SetDefaultSubobjectClass<UEnemyBodyStateComponent>(TEXT("Body")))
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Body = CastChecked<UEnemyBodyStateComponent>(GetBodyHits());
	AllowedRoles = {EEnemyRole::Cover};
	CoverUse.Cover = EEnemyCoverUse::Always;
}

bool AEnemySummoner::IsInRitual() const
{
	return GetAbilities()->IsUsing(EnemyTags::Ability_Ritual);
}

void AEnemySummoner::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Body->Follow(EnemyTags::Ability_Ritual);
	}
}
