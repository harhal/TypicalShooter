// The weapon's final parameters: the receiver base read from the attack attributes, changed by the character stats
// (receiver abilities R7, R11). Enemies have no stats set and keep their base (R24).

#pragma once

#include "CoreMinimal.h"
#include "Shooting/AttackTypes.h"

class UAbilitySystemComponent;
struct FCharacterStatValues;

namespace WeaponStats
{
	/** Weapon Damage scales every damage type, Fire Rate divides the shot and burst intervals, Accuracy divides the aim
	 *  kick and the spread growth (R12). */
	TYPICALSHOOTER_API void Apply(FAttackStats& Stats, const FCharacterStatValues& Bonuses);
	TYPICALSHOOTER_API void Apply(FAttackStats& Stats, const UAbilitySystemComponent& Asc);

	/** ReadStats of Slot with Apply on top: what a shot of the weapon uses. */
	TYPICALSHOOTER_API FAttackStats Read(const UAbilitySystemComponent& Asc, EAttackSlot Slot);
}
