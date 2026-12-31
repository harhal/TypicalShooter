// The ports of an item asset for the item editor (ItemUpgrades R31): its own ones and the layouts its loot picks from.

#pragma once

#include "CoreMinimal.h"

class UItemDefinition;
enum class EHexFace : uint8;
struct FGameplayTag;
struct FItemPort;

namespace ItemPortsEdit
{
	/** Ports of a loot layout, INDEX_NONE = the item's own; null if there are none to edit. */
	TYPICALSHOOTEREDITOR_API const TArray<FItemPort>* Find(const UItemDefinition& Item, int32 Layout);
	TYPICALSHOOTEREDITOR_API int32 GetLayoutCount(const UItemDefinition& Item);
	/** Undoable. The port on Face takes Takes, a role or a kind of resource, and keeps the rest of its data; no tag = no port.
	 *  False if nothing changed. */
	TYPICALSHOOTEREDITOR_API bool SetPort(UItemDefinition& Item, int32 Layout, EHexFace Face, const FGameplayTag& Takes);
}
