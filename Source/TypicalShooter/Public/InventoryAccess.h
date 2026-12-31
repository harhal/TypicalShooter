// Which inventories a player may move items in; the server asks before every request of a client.

#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UInventoryComponent;

namespace InventoryAccess
{
	/** The controlled pawn's own inventory, or what this player finds in a container the pawn stands next to. */
	TYPICALSHOOTER_API bool IsAllowed(const APlayerController& Player, const UInventoryComponent* Inventory);
}
