#include "ItemAbilities/ItemTrigger.h"

namespace ItemTriggerTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger, "Item.Trigger", "What may set another ability off (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Hit_Target, "Item.Trigger.Hit.Target", "A shot hit somebody who takes damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Hit_World, "Item.Trigger.Hit.World", "A shot hit a wall, the floor or a thing that takes no damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Kill, "Item.Trigger.Kill", "A shot or its explosion killed somebody (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Explosion, "Item.Trigger.Explosion", "A shot exploded (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Limit, "Item.Trigger.Limit", "A shot reached the end of its range and has hit nobody (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Flight, "Item.Trigger.Flight", "A shot flies for as long as its weapon says: Trigger Flight Time (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Shot, "Item.Trigger.Shot", "One of every few shots of the weapon: Trigger Every Shots (ItemUpgrades R42)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Overheat, "Item.Trigger.Overheat", "The cooling button was pressed in the window of the jammed slot (ItemUpgrades R20a)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Absorbed, "Item.Trigger.Absorbed", "The ability absorbed an item at its port (ItemUpgrades R54)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_Collision, "Item.Trigger.Dodge.Collision", "A dodge stopped at an enemy (ItemUpgrades R53)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_Pass, "Item.Trigger.Dodge.Pass", "A dodge went through an enemy (ItemUpgrades R53)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Heat_Jammed, "Item.Trigger.Heat.Jammed", "The heat of the slot reached its limit (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Heat_Cold, "Item.Trigger.Heat.Cold", "The jammed slot has cooled down to 0 (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Shield_Block, "Item.Trigger.Shield.Block", "The shield stopped a hit or a part of it (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Jump_Ground, "Item.Trigger.Jump.Ground", "A jump from the ground (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Jump_Air, "Item.Trigger.Jump.Air", "A jump in the air (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Jump_Landing, "Item.Trigger.Jump.Landing", "The character landed, after a jump or a fall (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_Start, "Item.Trigger.Dodge.Start", "A dodge began (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Dodge_End, "Item.Trigger.Dodge.End", "A dodge is over, whatever ended it (ItemUpgrades R52)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trigger_Reborn, "Item.Trigger.Reborn", "The item saved its owner from death (ItemUpgrades R52)");
}
