// An item the character starts with. The set itself is
// BP_FirstPersonCharacter's StartingItems, edited by hand.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InventoryItemManifest.h"
#include "StartingInventoryItem.generated.h"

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
