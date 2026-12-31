// Native gameplay tags used by the shooting feature.

#pragma once

#include "NativeGameplayTags.h"

namespace ShootingTags
{
	/** Damage types: keys of FShotDamage::Amounts. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Physical);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Acid);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Electric);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Plasma);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Ice);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Type_Radiation);

	/** What a damage does besides its amounts: FShotDamage::Tags. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Trait);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Trait_Piercing);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Trait_Sticky);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Trait_HurtsShooter);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Trait_Burning);

	/** All concrete damage types, in a fixed order. */
	TYPICALSHOOTER_API TConstArrayView<FGameplayTag> GetDamageTypes();

}
