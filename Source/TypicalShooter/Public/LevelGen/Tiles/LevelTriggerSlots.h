// Reading the trigger slots of a tile prefab from its class, without spawning it (PuzzleSlots R2).

#pragma once

#include "CoreMinimal.h"

/** A trigger slot in its prefab's frame. */
struct TYPICALSHOOTER_API FLevelTileTriggerSlot
{
	FTransform Transform;
	/** Bits of EArenaTriggerKind (ULevelTriggerSlotComponent::Kinds). */
	int32 Kinds = 0;

	/** Takes a trigger of this kind (an EArenaTriggerKind). */
	template <typename TKind>
	bool Accepts(const TKind Kind) const { return (Kinds & (1 << static_cast<int32>(Kind))) != 0; }
};

namespace LevelTriggerSlots
{
	/** Slots of Prefab's native components and blueprint components (with their overrides), in the prefab's frame. */
	TYPICALSHOOTER_API TArray<FLevelTileTriggerSlot> Collect(const UClass* Prefab);
}
