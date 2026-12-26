#include "Enemies/Abilities/EnemyInvulnerableEffect.h"

#include "Enemies/Abilities/EnemyTags.h"
#include "GameplayEffectComponents/ImmunityGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "Shooting/ShotDamageEffect.h"

UEnemyInvulnerableEffect::UEnemyInvulnerableEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	UTargetTagsGameplayEffectComponent* Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("Tags"));
	GEComponents.Add(Tags);
	FInheritedTagContainer Granted;
	Granted.AddTag(EnemyTags::State_Invulnerable);
	Tags->SetAndApplyTargetTagChanges(Granted);

	UImmunityGameplayEffectComponent* Immunity = CreateDefaultSubobject<UImmunityGameplayEffectComponent>(TEXT("Immunity"));
	GEComponents.Add(Immunity);
	Immunity->ImmunityQueries.AddDefaulted_GetRef().EffectDefinition = UShotDamageEffect::StaticClass();
}
