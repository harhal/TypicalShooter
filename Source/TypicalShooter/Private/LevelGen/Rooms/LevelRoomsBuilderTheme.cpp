// ALevelRoomsBuilder: the look of the built level (Run R15-R17, BiomeSettings R4) — the style of a piece, the theme's
// colours and light tint, on every machine with the pieces; the doors in their styles (TileActor R16), on the server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "Components/LightComponent.h"

const ULevelRoomStyle* ALevelRoomsBuilder::GetRoomStyle(const int32 Block) const
{
	return RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
}

const ULevelArenaStyle* ALevelRoomsBuilder::GetArenaStyle(const int32 Block) const
{
	return Cast<ULevelArenaStyle>(GetRoomStyle(Block));
}

const ULevelRoomStyle* ALevelRoomsBuilder::GetPieceStyle(const FLevelRoomPiece& Piece) const
{
	auto StyleAt = [this](const FLevelCell& Cell) -> const ULevelRoomStyle*
	{
		// A tall arena's air walls take its style too.
		const int32 Owner = Layout.GetBlockAt(Cell);
		const int32 Block = Owner != INDEX_NONE ? Owner : Layout.GetAirBlockAt(Cell);
		return GetRoomStyle(Block);
	};
	const bool bFace = Piece.Kind == ELevelRoomPieceKind::Wall;
	if (bFace)
	{
		const FLevelCell OtherCell = LevelCells::GetNeighbor(Piece.Cell, Piece.Dir);
		const int32 FirstOwner = Layout.GetBlockAt(Piece.Cell);
		const int32 FirstBlock = FirstOwner != INDEX_NONE ? FirstOwner : Layout.GetAirBlockAt(Piece.Cell);
		const int32 OtherOwner = Layout.GetBlockAt(OtherCell);
		const int32 OtherBlock = OtherOwner != INDEX_NONE ? OtherOwner : Layout.GetAirBlockAt(OtherCell);
		const bool bFirstArena = Layout.Blocks.IsValidIndex(FirstBlock) && Layout.Blocks[FirstBlock].IsArena();
		const bool bOtherArena = Layout.Blocks.IsValidIndex(OtherBlock) && Layout.Blocks[OtherBlock].IsArena();
		if (bFirstArena || bOtherArena)
		{
			return StyleAt(bFirstArena ? Piece.Cell : OtherCell);
		}
	}
	const ULevelRoomStyle* Style = StyleAt(Piece.Cell);
	return Style || !bFace ? Style : StyleAt(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir));
}

const ULevelRoomStyle* ALevelRoomsBuilder::GetDoorStyle(const FLevelDoor& Door) const
{
	for (const int32 Block : {Door.BlockA, Door.BlockB})
	{
		if (Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena())
		{
			return GetRoomStyle(Block);
		}
	}
	return GetRoomStyle(Door.BlockA);
}

UClass* ALevelRoomsBuilder::PickDoor(const int32 Index)
{
	const FLevelDoor& Door = Layout.Doors[Index];
	// A puzzle's follow-up fight in a corridor locks its doors but the reward rooms' walls.
	const bool bFight = Door.State != ELevelDoorState::RewardRoomWall && Layout.Puzzles.ContainsByPredicate([this, &Door](const FLevelArenaPuzzle& Puzzle)
	{
		return Door.Joins(Puzzle.Block) && !Layout.Blocks[Puzzle.Block].IsArena();
	});
	return PickActorTile(ELevelTileRole::Door, GetDoorStyle(Door), Index, TileStateNeeds::ForDoor(Door.bHeldOpen ? ELevelDoorState::Mechanism : Door.State, bFight));
}

void ALevelRoomsBuilder::SetUpDoors()
{
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const FLevelDoor& Door = Layout.Doors[Index];
		ALevelDoor* Actor = nullptr;
		// Stairs are an open ramp: no door actor.
		UClass* Class = LevelCells::IsVertical(Door.Dir) ? nullptr : PickDoor(Index);
		if (Class)
		{
			const FTransform Transform = Geometry.GetFaceTransform(Door.Cell, Door.Dir);
			Actor = GetWorld()->SpawnActorDeferred<ALevelDoor>(Class, Transform, this);
			Actor->SetState(Door.State);
			Actor->FinishSpawning(Transform);
			Actor->SetLook(Biome ? Biome->Theme.Get() : nullptr, GetDoorStyle(Door));
		}
		Doors.Add(Actor);
	}
}

FLevelThemeColors ALevelRoomsBuilder::GetThemeColors() const
{
	return FLevelPieceSpawner::GetColors(Biome ? Biome->Theme.Get() : nullptr);
}

void ALevelRoomsBuilder::ApplyLights()
{
	const ULevelTheme* Theme = Biome ? Biome->Theme.Get() : nullptr;
	if (!Theme || !Theme->bLightTint)
	{
		return;
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetLightColor(Theme->LightTint);
	}
}
