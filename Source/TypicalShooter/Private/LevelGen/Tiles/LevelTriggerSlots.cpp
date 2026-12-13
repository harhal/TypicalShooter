// Reading the trigger slots of a tile prefab from its class, without spawning it (PuzzleSlots R2).

#include "LevelGen/Tiles/LevelTriggerSlots.h"

#include "LevelGen/Tiles/LevelTileComponents.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

TArray<FLevelTileTriggerSlot> LevelTriggerSlots::Collect(const UClass* Prefab)
{
	TArray<FLevelTileTriggerSlot> Slots;
	LevelTileComponents::ForEach(Prefab, [&Slots](const UActorComponent& Component, const FTransform& Transform)
	{
		if (const ULevelTriggerSlotComponent* Slot = Cast<ULevelTriggerSlotComponent>(&Component))
		{
			Slots.Add({Transform, Slot->Kinds});
		}
	});
	return Slots;
}
