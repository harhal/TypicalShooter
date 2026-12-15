// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3, BiomeSettings R7).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetDefaultPrefab(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Railing: return TSoftClassPtr<AActor>(ALevelRailing::StaticClass());
	case ELevelRoomPieceKind::Grate: return TSoftClassPtr<AActor>(ALevelGrate::StaticClass());
	default: return TSoftClassPtr<AActor>();
	}
}

const ULevelTile* LevelRoomPiecePrefabs::PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, const int32 Seed)
{
	return Set ? LevelTiles::Pick(*Set, Query, Seed) : nullptr;
}

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, const int32 Seed)
{
	if (!Set)
	{
		return GetDefaultPrefab(Piece);
	}

	// These structural pieces share a canonical role with ordinary tiles, but must keep
	// their dedicated actor behavior when chosen from a role group.
	UClass* RequiredClass = nullptr;
	if (Piece.Kind == ELevelRoomPieceKind::Railing)
	{
		RequiredClass = ALevelRailing::StaticClass();
	}
	else if (Piece.Kind == ELevelRoomPieceKind::Grate)
	{
		RequiredClass = ALevelGrate::StaticClass();
	}
	else if (Piece.Kind == ELevelRoomPieceKind::Floor)
	{
		RequiredClass = ALevelGrate::StaticClass(); // excluded below
	}

	const FLevelTileQuery Query = LevelTiles::MakeQuery(Piece);
	ULevelTileSet* Filtered = nullptr;
	if (RequiredClass)
	{
		Filtered = NewObject<ULevelTileSet>();
		FLevelTileSetRole& Dest = Filtered->Roles.AddDefaulted_GetRef();
		Dest.Role = Query.Role;
		const auto AddIfMatching = [&Dest, RequiredClass, &Piece](const ULevelTile* Tile, const float Weight)
		{
			if (!Tile || Tile->Role != LevelTiles::GetRole(Piece)) return;
			UClass* PrefabClass = Tile->Prefab.LoadSynchronous();
			const bool bMatch = Piece.Kind == ELevelRoomPieceKind::Floor
				? !(PrefabClass && PrefabClass->IsChildOf(RequiredClass))
				: (PrefabClass && PrefabClass->IsChildOf(RequiredClass));
			if (bMatch)
			{
				Dest.Entries.Add({Tile, Weight});
			}
		};
		if (const FLevelTileSetRole* Role = Set->Roles.FindByPredicate([&Query](const FLevelTileSetRole& Candidate) { return Candidate.Role == Query.Role; }))
		{
			for (const FLevelTileSetEntry& Entry : Role->Entries) AddIfMatching(Entry.Tile, Entry.Weight);
		}
	}
	const ULevelTile* Tile = PickTile(Filtered ? Filtered : Set, Query, Seed);
	return Tile && !Tile->Prefab.IsNull() ? Tile->Prefab : GetDefaultPrefab(Piece);
}

