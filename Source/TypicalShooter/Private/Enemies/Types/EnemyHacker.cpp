#include "Enemies/Types/EnemyHacker.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyHacker::AEnemyHacker()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Beam = CreateDefaultSubobject<UEnemyBeamComponent>(TEXT("Beam"));
	Beam->Kinds = {EEnemyTelegraphKind::Channel};

	// The antenna sticks up behind the head, inside the capsule (a capsule hit finds it).
	Antenna = CreateDefaultSubobject<UEnemyWeakSpotComponent>(TEXT("Antenna"));
	Antenna->SetupAttachment(GetCapsuleComponent());
	Antenna->Kind = EEnemyWeakSpotKind::Core;
	Antenna->MarkerColor = EHudColor::Danger;
}

bool AEnemyHacker::IsChanneling() const
{
	return GetAbilities()->IsUsing(EnemyTags::Ability_Channel);
}

void AEnemyHacker::ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location)
{
	if (Spot.Kind == EEnemyWeakSpotKind::Core)
	{
		GetAbilities()->Cancel(EnemyTags::Ability_Channel);
	}
}
