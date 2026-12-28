#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role, "Item.Role", "What an upgrade is for a base: a base's port takes the upgrades of its role");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property, "Item.Property", "Numbers of an item; described in Project Settings -> Game -> Item Build");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trait, "Item.Trait", "What an item either has or has not");
}
