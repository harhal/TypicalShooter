// Spawns the static pieces of a layered level (LevelRooms R20, LevelTiles R3).

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "Engine/World.h"
#include "TypicalShooter.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/LevelTheme.h"

FLevelPieceSpawner::FLevelPieceSpawner(UWorld& InWorld, const FLevelRoomGeometry& InGeometry)
	: World(InWorld), Geometry(InGeometry)
{
}

void FLevelPieceSpawner::SpawnAll(const TArray<FLevelRoomPiece>& Pieces, const int32 Seed)
{
	CurrentPieces = Pieces;
	CurrentSeed = Seed;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		if (!bDoors && Pieces[Index].Kind == ELevelRoomPieceKind::Door)
		{
			continue;
		}
		const int32 PieceSeed = LevelTiles::MakePieceSeed(Seed, Index);
		SpawnPiece(Pieces[Index], PieceSeed);
	}
}

AActor* FLevelPieceSpawner::SpawnPiece(const FLevelRoomPiece& Piece, const int32 PieceSeed)
{
	const ULevelTileSet* Set = GetPieceTileSet(Piece);
	const TSoftClassPtr<AActor> Prefab = LevelRoomPiecePrefabs::GetPrefab(Set, Piece, PieceSeed);
	if (Prefab.IsNull())
	{
		// A style without a tile of the role (an error of the style's validation): the piece is left out.
		const ELevelTileRole MissingRole = LevelTiles::GetRole(Piece);
		if (!ReportedMissing.Contains(MissingRole))
		{
			ReportedMissing.Add(MissingRole);
			UE_LOG(LogTypicalShooter, Warning, TEXT("Level pieces: no %s tile in %s, such pieces are left out"),
				*StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(MissingRole)), Set ? *Set->GetName() : TEXT("(no tile set)"));
		}
		return nullptr;
	}
	AActor* First = SpawnTile(Prefab, Piece, GetPieceTransform(Geometry, Piece), 0);
	if (Piece.Kind == ELevelRoomPieceKind::Chamfer)
	{
		// The prefab is one layer high: a taller chamfer is a stack of them (ChamferKinds R4).
		for (int32 Layer = 1; Layer < Piece.Layers; ++Layer)
		{
			SpawnTile(Prefab, Piece, Geometry.GetChamferTransform(Piece.Cell, Piece.Chamfer, Layer), Layer);
		}
	}
	return First;
}

AActor* FLevelPieceSpawner::SpawnTile(const TSoftClassPtr<AActor>& Prefab, const FLevelRoomPiece& Piece, const FTransform& Transform, const int32 Layer)
{
	AActor* Actor = Spawn(Prefab, Transform);
	if (Actor)
	{
		const ELevelTileRole Role = LevelTiles::GetRole(Piece);
		const ULevelRoomStyle* Style = GetPieceStyle(Piece);
		// The context first: the prefab may rebuild its geometry for it, then the look covers what it built.
		if (ALevelTileActor* TileActor = Cast<ALevelTileActor>(Actor))
		{
			FLevelTileContext Context;
			Context.Variant = LevelTiles::GetVariant(Piece);
			Context.LevelNumber = LevelNumber;
			Context.Seed = HashCombine(::GetTypeHash(CurrentSeed), GetTypeHash(Piece.Cell));
			Context.StackLayers = Piece.Kind == ELevelRoomPieceKind::Chamfer ? FMath::Max(Piece.Layers, 1) : 1;
			Context.Cell = FIntVector(FMath::RoundToInt(Piece.Cell.Hex.GetQ()), FMath::RoundToInt(Piece.Cell.Hex.GetR()), Piece.Cell.Layer + Layer);
			if (Theme)
			{
				Context.ThemeMaterial = Theme->ThemeMaterial;
				Context.ThemeColors = Theme->Colors;
			}
			if (Style)
			{
				if (const FLevelMaterialOverride* Override = Style->FindMaterialOverride(Role))
				{
					Context.MaterialOverride = Override->Material;
				}
			}
			for (const FLevelCell& NeighborCell : LevelCells::GetFaceNeighbors(Piece.Cell))
			{
				for (const FLevelRoomPiece& Candidate : CurrentPieces)
				{
					if (Candidate.Cell == NeighborCell)
					{
						FLevelTileNeighborContext& Neighbor = Context.Neighbors.AddDefaulted_GetRef();
						Neighbor.Role = LevelTiles::GetRole(Candidate);
						Neighbor.RelativeCell = FIntPoint(FMath::RoundToInt(NeighborCell.Hex.GetQ() - Piece.Cell.Hex.GetQ()), FMath::RoundToInt(NeighborCell.Hex.GetR() - Piece.Cell.Hex.GetR()));
						Neighbor.LayerDelta = NeighborCell.Layer - Piece.Cell.Layer;
					}
				}
			}
			TileActor->SetTileContext(Context);
		}
		ApplyLook(*Actor, Role, Theme, Style);
		ApplyLamps(*Actor, Theme);
	}
	return Actor;
}

AActor* FLevelPieceSpawner::Spawn(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform)
{
	UClass* Class = Prefab.LoadSynchronous();
	if (!Class)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (bTransient)
	{
		Params.ObjectFlags |= RF_Transient;
		Params.bAllowDuringConstructionScript = true;
	}
	AActor* Actor = World.SpawnActor<AActor>(Class, Transform * Origin, Params);
	if (Actor)
	{
		if (!Tag.IsNone())
		{
			Actor->Tags.Add(Tag);
		}
		Spawned.Add(Actor);
	}
	return Actor;
}

FTransform FLevelPieceSpawner::GetPieceTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Floor:
	case ELevelRoomPieceKind::Grate:
		return FTransform(Placement.GetCellLocation(Piece.Cell));
	case ELevelRoomPieceKind::Chamfer:
		return Placement.GetChamferTransform(Piece.Cell, Piece.Chamfer, 0);
	case ELevelRoomPieceKind::Ramp:
		return FTransform(FRotator(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Piece.Dir)), 0.f), Placement.GetCellLocation(Piece.Cell));
	default:
		return Placement.GetFaceTransform(Piece.Cell, Piece.Dir);
	}
}

const ULevelRoomStyle* FLevelPieceSpawner::GetPieceStyle(const FLevelRoomPiece& Piece) const
{
	return GetStyle ? GetStyle(Piece) : nullptr;
}

const ULevelTileSet* FLevelPieceSpawner::GetPieceTileSet(const FLevelRoomPiece& Piece) const
{
	const ULevelRoomStyle* Style = GetPieceStyle(Piece);
	return Style && Style->TileSet ? Style->TileSet.Get() : TileSet;
}
