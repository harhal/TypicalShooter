#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role, "Item.Role", "What an upgrade is for a base: a base's port takes the upgrades of its role");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property, "Item.Property", "Numbers of an item; described in Project Settings -> Game -> Item Build");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trait, "Item.Trait", "What an item either has or has not");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_State, "Item.State", "Numbers an item remembers between uses, written by its ability");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_MaxHeat, "Item.Property.MaxHeat", "Heat a weapon jams at");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Cooling, "Item.Property.Cooling", "Heat a weapon loses per second");
}
