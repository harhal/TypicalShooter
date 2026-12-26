#include "Enemies/Types/EnemyHacker.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"

AEnemyHacker::AEnemyHacker()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Beam = CreateDefaultSubobject<UEnemyBeamComponent>(TEXT("Beam"));
	Beam->Kinds = {EEnemyTelegraphKind::Channel};
}

bool AEnemyHacker::IsChanneling() const
{
	return GetAbilities()->IsUsing(EnemyTags::Ability_Channel);
}
