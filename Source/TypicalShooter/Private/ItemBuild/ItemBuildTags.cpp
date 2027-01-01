#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role, "Item.Role", "What an upgrade is for a base: a base's port takes the upgrades of its role");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property, "Item.Property", "Numbers of an item; described in Project Settings -> Game -> Item Build");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_State, "Item.State", "Numbers an item remembers between uses, written by its ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trait, "Item.Trait", "What an item can do besides its numbers; the traits of its damage are under Damage.Trait");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Trait_PassesEnemies, "Item.Trait.PassesEnemies", "A dodge goes through enemies (ItemUpgrades R53)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role_Weapon, "Item.Role.Weapon", "Works in a weapon slot (ItemUpgrades R1)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role_Shield, "Item.Role.Shield", "Works in the shield slot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role_Jump, "Item.Role.Jump", "Works in the jump slot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role_Dodge, "Item.Role.Dodge", "Works in the dodge slot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Role_Rebirth, "Item.Role.Rebirth", "Works in the rebirth slot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Power, "Item.Property.Power", "Power of an item; conditions of upgrades look at it");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_RequiredPower, "Item.Property.RequiredPower", "Power without which a weapon does not fire");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_MaxHeat, "Item.Property.MaxHeat", "Heat a weapon jams at and a shield overheats at");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Cooling, "Item.Property.Cooling", "Heat an item loses per second");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_HeatPerShot, "Item.Property.HeatPerShot", "Heat a shot adds to the weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_HeatPerUse, "Item.Property.HeatPerUse", "Heat an item's ability adds to its slot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_CritChance, "Item.Property.CritChance", "Chance of a projectile to crit, percent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_CritDamage, "Item.Property.CritDamage", "Percent a crit adds to the base crit multiplier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_ExplosionDamage, "Item.Property.ExplosionDamage", "Damage in the centre of the explosion of a shot");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_ExplosionRadius, "Item.Property.ExplosionRadius", "Radius of the explosion of a shot; without it shots do not explode");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_FuseTime, "Item.Property.FuseTime", "Time from the shot to the explosion of a grenade");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Push, "Item.Property.Push", "Speed a hit wants to push its target with, cm/s");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Stun, "Item.Property.Stun", "Stun a hit builds up");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_ExplosionPush, "Item.Property.ExplosionPush", "Speed the explosion of a shot pushes with in its centre, cm/s");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_ExplosionStun, "Item.Property.ExplosionStun", "Stun the explosion of a shot builds up in its centre");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Armor, "Item.Property.Armor", "Points of armor a shield gives: Armor / (Armor + 100) less damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_Jumps, "Item.Property.Jumps", "Jumps till landing, the first one included");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_JumpSpeed, "Item.Property.JumpSpeed", "Upward speed a jump starts with");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_DodgeDistance, "Item.Property.DodgeDistance", "How far a dodge goes");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Property_RebirthHealth, "Item.Property.RebirthHealth", "Health after a rebirth, percent of the maximum");
}
