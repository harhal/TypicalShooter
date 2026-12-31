// The shield a setup has in the shield slot of its inventory (BalanceLab R11, ItemUpgrades R23): it stops hits by itself, they heat it,
// and overheated it passes everything until it is cold. A copy starts cold.

#pragma once

#include "CoreMinimal.h"
#include "ItemBuild/SlotHeat.h"

struct FBalanceSetupItem;
struct FBalanceSetupStats;
struct FItemBuildValues;
struct FShotDamage;

class TYPICALSHOOTEREDITOR_API FBalanceItemShield
{
public:
	explicit FBalanceItemShield(const FItemBuildValues& Values);

	/** Takes what the shield stops out of InOutDamage; times never go back. */
	void Absorb(float Time, FShotDamage& InOutDamage);

private:
	FSlotHeat Heat;
	float Limit;
};

namespace BalanceItemShield
{
	/** Gives Stats the shield in the shield slot and its armor. The slot counts even though its area is closed at the start: the setup
	 *  has a shield there on purpose. */
	TYPICALSHOOTEREDITOR_API void AddTo(FBalanceSetupStats& Stats, TConstArrayView<FBalanceSetupItem> Items);
}
