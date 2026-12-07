// Ready-made power source items (power sources R4, R6, R16, R17): the three converters, batteries and souls, with names,
// descriptions and pixel icons. Used by the starting loadout and the ApplyPowerSourcesContent commandlet (level
// containers).

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemManifest.h"

namespace PowerSourceItems
{
	/** Power 1, 4 charges, refills in 1.5 s for 5 % of max health; the starting source. */
	TYPICALSHOOTER_API FInventoryItemManifest MakePainConverter();
	/** Power 2, 6 charges, refills in 2 s from 1 charged battery. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeEnergyConverter();
	/** Power 3, 10 charges, refills in 1 s from 1 soul: the strongest. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeSoulConverter();
	/** A charged battery. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeBattery();
	TYPICALSHOOTER_API FInventoryItemManifest MakeSoul();
}
