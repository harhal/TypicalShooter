// Reading the slots of a tile prefab from its class, without spawning it (PuzzleSlots R2).

#pragma once

#include "CoreMinimal.h"

/** A slot in its prefab's frame. */
struct TYPICALSHOOTER_API FLevelTileSlot
{
	FTransform Transform;
	/** Bits of ELevelSlotKind (ULevelSlotComponent::Kinds). */
	int32 Kinds = 0;

	/** Takes an object of this kind (an ELevelSlotKind or an EArenaTriggerKind). */
	template <typename TKind>
	bool Accepts(const TKind Kind) const { return (Kinds & (1 << static_cast<int32>(Kind))) != 0; }
};

namespace LevelSlots
{
	/** Slots of Prefab's native components and blueprint components (with their overrides), in the prefab's frame. */
	TYPICALSHOOTER_API TArray<FLevelTileSlot> Collect(const UClass* Prefab);
}
