#include "Enemies/Types/EnemyHacker.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"

AEnemyHacker::AEnemyHacker()
	: Super(FObjectInitializer::Get().SetDefaultSubobjectClass<UEnemyBodyStateComponent>(TEXT("Body")))
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Beam = CreateDefaultSubobject<UEnemyBeamComponent>(TEXT("Beam"));
	Body = CastChecked<UEnemyBodyStateComponent>(GetBodyHits());
	Beam->Kinds = {EEnemyTelegraphKind::Channel};
}

void AEnemyHacker::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Body->Follow(EnemyTags::Ability_Channel);
	}
}

bool AEnemyHacker::IsChanneling() const
{
	return GetAbilities()->IsUsing(EnemyTags::Ability_Channel);
}
