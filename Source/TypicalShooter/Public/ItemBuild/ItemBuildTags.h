// Roots of the tags items are described with (ItemUpgrades R5, R9), and the properties and traits the game's rules read. All other roles,
// properties and traits are added in Config/DefaultGameplayTags.ini, without code.

#pragma once

#include "NativeGameplayTags.h"

namespace ItemBuildTags
{
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Role);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_State);

	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Role_Weapon);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Role_Shield);

	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_MaxHeat);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_Cooling);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_HeatPerShot);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_CritChance);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_CritDamage);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_ExplosionDamage);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_ExplosionRadius);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_FuseTime);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Property_Armor);
}
