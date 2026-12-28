// A player setup of the balance lab and what it amounts to (BalanceLab R1, R2): items on the grid, resolved by the game's
// own rules without a world.

#pragma once

#include "BalanceLab/BalanceItemShield.h"
#include "BalanceLab/BalancePower.h"
#include "CoreMinimal.h"
#include "Grenade/GrenadeTypes.h"
#include "HhAxialCoord.h"
#include "InventoryItemManifest.h"
#include "Shield/ShieldTypes.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/ShotModifier.h"
#include "Stats/CharacterStats.h"

/** An item of a setup lying on the grid. */
struct FBalanceSetupItem
{
	FInventoryItemManifest Manifest;
	FHhAxialCoord Location;
	/** Clockwise 60-degree steps. */
	int32 Rotation = 0;
};

/** The weapon of a setup: a receiver with the setup's bonuses applied, or the item in the weapon slot (BalanceItemWeapon.h). */
struct FBalanceWeapon
{
	FAttackStats Stats;
	/** Of one projectile, in the centre of its explosion (ItemUpgrades R4); the head does not multiply it. */
	float ExplosionDamage = 0.f;
	/** Projectiles of one shot: the points of the ability's pattern. */
	int32 NumProjectiles = 1;
	int32 MagazineSize = 1;
	float ReloadTime = 0.f;
	/** Feeding sources with charges: each pays one per magazine (power sources R8). */
	int32 NumChargedSources = 0;

	/** One projectile and its explosion, without a crit. */
	float GetHitDamage(const float HeadMultiplier = 1.f) const { return Stats.Damage.GetTotal() * HeadMultiplier + ExplosionDamage; }
};

/** What a setup gives the player. A receiver that would not work without the item builds is unset. */
struct TYPICALSHOOTEREDITOR_API FBalanceSetupStats
{
	TOptional<FBalanceWeapon> Weapon;
	/** Base parameters: the bonuses go through GrenadeStats::MakeSnapshot at the throw. */
	TOptional<FGrenadeParams> Grenade;
	TOptional<FShieldSnapshot> Shield;
	/** The item in the shield slot, cold. Its armor is among the bonuses. */
	TOptional<FBalanceItemShield> ItemShield;
	FCharacterStatValues Bonuses;
	/** What the uses of the receivers cost. */
	FBalanceSupply Supply;
	/** A reached step applies a gameplay effect the lab does not count (R2, assumptions). */
	bool bHasUncountedEffects = false;
};

namespace BalanceSetup
{
	/** Resolves Items with every source charged. */
	TYPICALSHOOTEREDITOR_API FBalanceSetupStats Resolve(TConstArrayView<FBalanceSetupItem> Items);

	/** Attack parameters of a receiver or an enemy: BaseStats, the rest neutral. */
	TYPICALSHOOTEREDITOR_API FAttackStats ResolveAttack(TConstArrayView<FAttackStatBonus> BaseStats);
}
