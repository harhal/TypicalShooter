#include "ItemAbilities/ItemAttackStats.h"

#include "ItemAbilities/ItemExplosion.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/ShootingSettings.h"
#include "Shooting/ShootingTags.h"

namespace ItemAttackStats
{
	FAttackStats Resolve(const FItemBuildValues& Values)
	{
		const UShootingSettings& Settings = *GetDefault<UShootingSettings>();
		FAttackStats Stats = UAttackAttributeSet::ResolveStats([&Values, &Settings](const EAttackAttribute Attribute)
		{
			const FGameplayTag* Property = Settings.ItemProperties.Find(Attribute);
			const float* Value = Property ? Values.Properties.Find(*Property) : nullptr;
			// A piercing shot loses only what the item says.
			return Value ? *Value : Attribute == EAttackAttribute::DamageLoss ? 0.f : UAttackAttributeSet::GetDefaultValue(Attribute);
		});
		Stats.Damage.Tags = Values.Traits;
		return Stats;
	}

	bool HasRequiredPower(const FItemBuildValues& Values)
	{
		return Values.Get(ItemBuildTags::Item_Property_Power) >= Values.Get(ItemBuildTags::Item_Property_RequiredPower);
	}

	FHitPush ResolvePush(const FItemBuildValues& Values)
	{
		return { Values.Get(ItemBuildTags::Item_Property_Push), Values.Get(ItemBuildTags::Item_Property_Stun) };
	}

	FShotExplosion ResolveExplosion(const FItemBuildValues& Values, const TInstancedStruct<FExplosionBehavior>& Own)
	{
		const FItemExplosion* Replacement = Values.FindReplacement<FItemExplosion>();
		FShotExplosion Explosion;
		Explosion.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Values.Get(ItemBuildTags::Item_Property_ExplosionDamage));
		Explosion.Damage.Tags = Values.Traits;
		Explosion.Push = { Values.Get(ItemBuildTags::Item_Property_ExplosionPush), Values.Get(ItemBuildTags::Item_Property_ExplosionStun) };
		Explosion.Radius = Values.Get(ItemBuildTags::Item_Property_ExplosionRadius);
		Explosion.Behavior = Replacement && Replacement->Behavior.IsValid() ? Replacement->Behavior : Own;
		return Explosion;
	}
}
