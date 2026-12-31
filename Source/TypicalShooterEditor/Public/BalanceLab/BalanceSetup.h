// A player setup of the balance lab and what it amounts to (BalanceLab R1, R2): items on the grid, resolved by the game's
// own rules without a world.

#pragma once

#include "BalanceLab/BalanceItemShield.h"
#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InventoryItemManifest.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/ShotModifier.h"

/** An item of a setup lying on the grid. */
struct FBalanceSetupItem
{
	FInventoryItemManifest Manifest;
	FHhAxialCoord Location;
	/** Clockwise 60-degree steps. */
	int32 Rotation = 0;
};

/** The weapon of a setup: the item in the weapon slot with its upgrades (BalanceItemWeapon.h). */
struct FBalanceWeapon
{
	FAttackStats Stats;
	/** Of one projectile, in the centre of its explosion (ItemUpgrades R4); the head does not multiply it. */
	float ExplosionDamage = 0.f;
	/** Projectiles of one shot: the points of the ability's pattern. */
	int32 NumProjectiles = 1;
	/** Percent. */
	float CritChance = 0.f;
	float CritDamage = 0.f;
	/** Shots before it jams, the trigger kept pressed; 0 = never. */
	int32 ShotsToJam = 0;
	/** From the shot that jams it until it is cold. */
	float JamTime = 0.f;

	/** One projectile and its explosion, without a crit. */
	float GetHitDamage(const float HeadMultiplier = 1.f) const { return Stats.Damage.GetTotal() * HeadMultiplier + ExplosionDamage; }
};

/** What a setup gives the player. */
struct TYPICALSHOOTEREDITOR_API FBalanceSetupStats
{
	TOptional<FBalanceWeapon> Weapon;
	/** The item in the shield slot, cold. */
	TOptional<FBalanceItemShield> Shield;
	float Armor = 0.f;
};

namespace BalanceSetup
{
	TYPICALSHOOTEREDITOR_API FBalanceSetupStats Resolve(TConstArrayView<FBalanceSetupItem> Items);

	/** Attack parameters of an enemy: BaseStats, the rest neutral. */
	TYPICALSHOOTEREDITOR_API FAttackStats ResolveAttack(TConstArrayView<FAttackStatBonus> BaseStats);
}
