#include "LevelGen/Tiles/LevelStationValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomStations.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Recycling/RecyclingStationType.h"

void LevelStationValidation::CheckBiome(const ULevelBiome& Biome, TArray<FLevelTileIssue>& Issues)
{
	TArray<const URecyclingStationType*> Types;
	for (const TArray<FLevelArenaStyleEntry>* List : {&Biome.Rooms.BigArenaStyles, &Biome.Rooms.SmallArenaStyles})
	{
		for (const FLevelArenaStyleEntry& Entry : *List)
		{
			for (const URecyclingStationType* Type : Entry.Style && Entry.Style->Encounter ? ObjectPtrDecay(Entry.Style->Encounter->Stations) : TArray<const URecyclingStationType*>())
			{
				if (Type)
				{
					Types.AddUnique(Type);
				}
			}
		}
	}
	const ULevelTileSet* Set = Biome.Rooms.CorridorStyle ? Biome.Rooms.CorridorStyle->TileSet.Get() : nullptr;
	if (Types.IsEmpty() || !Set)
	{
		return;
	}
	FLevelTileQuery Query;
	Query.Role = ELevelTileRole::ChamferCorner;
	Query.bStation = true;
	if (LevelTiles::Pick(*Set, Query, 0).IsNull())
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no ChamferCorner tile with a Station slot: the arenas' service robots have nowhere to bring their cargo."),
			*Set->GetName())});
	}
	for (const URecyclingStationType* Type : Types)
	{
		if (!LevelRoomStations::PickStation(*Set, *Type, 0))
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no Station slot object of the kind %s the encounters ask for."), *Set->GetName(), *Type->GetName())});
		}
	}
}

void LevelStationValidation::CheckSlot(const ALevelTileActor& Tile, const FLevelTileSlot& Slot, TArray<FLevelTileIssue>& Issues)
{
	if (Slot.Accepts(ELevelSlotKind::Station) && Tile.TileRole != ELevelTileRole::ChamferCorner)
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("Only a ChamferCorner tile may have a Station slot: this one stays empty."))});
	}
}
