#include "LevelGen/Tiles/LevelTileSet.h"

#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTiles.h"

const ALevelTileActor* FLevelTileSetEntry::LoadTile() const
{
	const UClass* Class = TileClass.LoadSynchronous();
	return Class ? GetDefault<ALevelTileActor>(Class) : nullptr;
}

void ULevelTileSet::AddTile(const ELevelTileRole Role, const TSoftClassPtr<ALevelTileActor>& TileClass, const float Weight)
{
	FLevelTileSetRole* Group = Roles.FindByPredicate([Role](const FLevelTileSetRole& Candidate) { return Candidate.Role == Role; });
	if (!Group)
	{
		Group = &Roles.AddDefaulted_GetRef();
		Group->Role = Role;
	}
	Group->Entries.Add({TileClass, Weight});
}

float FLevelTileSetRole::GetChance(const int32 Index) const
{
	if (!Entries.IsValidIndex(Index) || !Entries[Index].IsUsable())
	{
		return 0.f;
	}
	// Chamfers for stations are picked among themselves (LevelTiles::Pick).
	const auto HoldsStation = [this](const FLevelTileSetEntry& Entry) { return Role == ELevelTileRole::ChamferCorner && LevelTiles::HoldsStation(Entry.TileClass); };
	const bool bStation = HoldsStation(Entries[Index]);
	float Total = 0.f;
	for (const FLevelTileSetEntry& Entry : Entries)
	{
		Total += Entry.IsUsable() && HoldsStation(Entry) == bStation ? Entry.Weight : 0.f;
	}
	return Entries[Index].Weight / Total;
}

const FLevelTileSetRole* ULevelTileSet::FindRole(const ELevelTileRole Role) const
{
	return Roles.FindByPredicate([Role](const FLevelTileSetRole& Group) { return Group.Role == Role; });
}

TArray<TSoftClassPtr<ALevelTileActor>> ULevelTileSet::GetTiles() const
{
	TArray<TSoftClassPtr<ALevelTileActor>> Result;
	for (const FLevelTileSetRole& Group : Roles)
	{
		for (const FLevelTileSetEntry& Entry : Group.Entries)
		{
			Result.Add(Entry.TileClass);
		}
	}
	return Result;
}

void ULevelTileSet::AddSlotObject(const ULevelSlotObject* Object, const float Weight)
{
	if (Object)
	{
		FLevelSlotObjectEntry& Entry = SlotObjects.AddDefaulted_GetRef();
		Entry.Object = Object;
		Entry.Weight = Weight;
	}
}
