#include "Enemies/Types/EnemySummoner.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/SummonerBodyComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemySummoner::AEnemySummoner()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Body = CreateDefaultSubobject<USummonerBodyComponent>(TEXT("Body"));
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
		UpdateBody();
	}
}

void AEnemySummoner::UpdateBody()
{
	const bool bRitual = IsInRitual();
	if (bWasInRitual && !bRitual)
	{
		const UEnemyAbility* Ritual = GetAbilities()->Find(EnemyTags::Ability_Ritual);
		RitualOutcome = Ritual->WasCompleted() ? ESummonerBodyState::Summon : ESummonerBodyState::RitualBreak;
	}
	bWasInRitual = bRitual;
	if (IsStaggered())
	{
		RitualOutcome = ESummonerBodyState::Calm; // the stagger showed the break already
	}
	Body->SetState(IsDead() ? ESummonerBodyState::Death
		: IsStaggered() ? ESummonerBodyState::Stagger
		: bRitual ? ESummonerBodyState::Ritual
		: RitualOutcome);
}
