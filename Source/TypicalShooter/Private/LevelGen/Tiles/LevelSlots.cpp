// Reading the slots of a tile prefab from its class, without spawning it (PuzzleSlots R2).

#include "LevelGen/Tiles/LevelSlots.h"

#include "LevelGen/Tiles/LevelTileComponents.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"

TArray<FLevelTileSlot> LevelSlots::Collect(const UClass* Prefab)
{
	TArray<FLevelTileSlot> Slots;
	LevelTileComponents::ForEach(Prefab, [&Slots](const UActorComponent& Component, const FTransform& Transform)
	{
		if (const ULevelSlotComponent* Slot = Cast<ULevelSlotComponent>(&Component))
		{
			Slots.Add({Transform, Slot->Kinds});
		}
	});
	return Slots;
}
