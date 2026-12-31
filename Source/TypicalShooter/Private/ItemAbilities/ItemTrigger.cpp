#include "ItemAbilities/ItemTrigger.h"

namespace ItemTriggerTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger, "Item.Trigger", "What may set another ability off (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Hit_Target, "Item.Trigger.Hit.Target", "A shot hit somebody who takes damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Hit_World, "Item.Trigger.Hit.World", "A shot hit a wall, the floor or a thing that takes no damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Overheat, "Item.Trigger.Overheat", "The cooling button was pressed in the window of the jammed slot (ItemUpgrades R20a)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Absorbed, "Item.Trigger.Absorbed", "The ability absorbed an item at its port (ItemUpgrades R54)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_Collision, "Item.Trigger.Dodge.Collision", "A dodge stopped at an enemy (ItemUpgrades R53)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_Pass, "Item.Trigger.Dodge.Pass", "A dodge went through an enemy (ItemUpgrades R53)");
}
