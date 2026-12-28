#include "ItemAbilities/ItemAttackStats.h"

#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/ShootingSettings.h"

namespace ItemAttackStats
{
	FAttackStats Resolve(const FItemBuildValues& Values)
	{
		const UShootingSettings& Settings = *GetDefault<UShootingSettings>();
		const bool bPiercing = Values.HasTrait(ItemBuildTags::Item_Trait_Piercing);
		return UAttackAttributeSet::ResolveStats([&Values, &Settings, bPiercing](const EAttackAttribute Attribute)
		{
			const bool bLoss = Attribute == EAttackAttribute::DamageLoss;
			if (bLoss && !bPiercing)
			{
				return 1.f;
			}
			const FGameplayTag* Property = Settings.ItemProperties.Find(Attribute);
			const float* Value = Property ? Values.Properties.Find(*Property) : nullptr;
			return Value ? *Value : bLoss ? 0.f : UAttackAttributeSet::GetDefaultValue(Attribute);
		});
	}
}
