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
