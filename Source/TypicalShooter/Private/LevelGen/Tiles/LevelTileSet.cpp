#include "LevelGen/Tiles/LevelTileSet.h"

void ULevelTileSet::AddTile(const ULevelTile* Tile, const float Weight)
{
	if (!Tile) return;
	FLevelTileSetRole* Group = Roles.FindByPredicate([Tile](const FLevelTileSetRole& Candidate) { return Candidate.Role == Tile->Role; });
	if (!Group)
	{
		Group = &Roles.AddDefaulted_GetRef();
		Group->Role = Tile->Role;
	}
	FLevelTileSetEntry& Entry = Group->Entries.AddDefaulted_GetRef();
	Entry.Tile = Tile;
	Entry.Weight = Weight;
}

float FLevelTileSetRole::GetChance(const int32 Index) const
{
	const auto IsUsable = [](const FLevelTileSetEntry& Entry) { return Entry.Tile && Entry.Weight > 0.f; };
	if (!Entries.IsValidIndex(Index) || !IsUsable(Entries[Index]))
	{
		return 0.f;
	}
	float Total = 0.f;
	for (const FLevelTileSetEntry& Entry : Entries)
	{
		Total += IsUsable(Entry) ? Entry.Weight : 0.f;
	}
	return Entries[Index].Weight / Total;
}

const FLevelTileSetRole* ULevelTileSet::FindRole(const ELevelTileRole Role) const
{
	return Roles.FindByPredicate([Role](const FLevelTileSetRole& Group) { return Group.Role == Role; });
}

TArray<TObjectPtr<const ULevelTile>> ULevelTileSet::GetTiles() const
{
	TArray<TObjectPtr<const ULevelTile>> Result;
	for (const FLevelTileSetRole& Group : Roles)
	{
		for (const FLevelTileSetEntry& Entry : Group.Entries)
		{
			Result.Add(Entry.Tile);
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
