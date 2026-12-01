// The character's starting items (power grid R6a: base attacks come from the starting set): a source in the
// centre, a rifle-like receiver in the primary slot, a shotgun-like receiver in the alternate slot and a double jump
// receiver in the air slot.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InventoryItemManifest.h"
#include "DefaultLoadout.generated.h"

/** An item placed into the character's inventory on the server at BeginPlay. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FStartingInventoryItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FInventoryItemManifest Manifest;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FHhAxialCoord Location;
};

namespace DefaultLoadout
{
	/** Source (power 1, all faces, no ammo) at the centre. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeStarterSource();
	/** Weapon receiver: automatic rifle, 10 physical, 8000 cm. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeRifleReceiver();
	/** Weapon receiver: 7-pellet shotgun, 6 physical per pellet, 3000 cm. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeShotgunReceiver();
	/** Grenade receiver: one grenade per throw, 40 physical in 400 cm, 1.5 s fuse, 6 s cooldown. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeGrenadeReceiver();
	/** Shield receiver: block, 60 capacity, 4 s, 8 s cooldown. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeShieldReceiver();

	/** Core in the centre, rifle / grenade / shield in their slots, a spare shotgun next to the core. */
	TYPICALSHOOTER_API TArray<FStartingInventoryItem> MakeStartingItems();
}
