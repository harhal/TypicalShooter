// ALevelRoomsBuilder: lifts in the lift shafts (LevelStructures R2a).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"

void ALevelRoomsBuilder::SetUpLifts()
{
	for (const FLevelDoor& Door : Layout.Doors)
	{
		if (!Door.bLift)
		{
			continue;
		}
		UClass* Class = PickActorTile(ELevelTileRole::Lift, Biome->Rooms.CorridorStyle, Lifts.Num());
		if (!Class)
		{
			return;
		}
		const bool bUp = Door.Dir == ELevelCellDir::Up;
		const FLevelCell Lower = bUp ? Door.Cell : Door.GetOtherCell();
		const FLevelCell Upper = bUp ? Door.GetOtherCell() : Door.Cell;
		const FTransform Transform(Geometry.GetCellLocation(Lower));
		ALevelLift* Lift = GetWorld()->SpawnActorDeferred<ALevelLift>(Class, Transform, this);
		Lift->TileSize = Geometry.TileSize;
		Lift->Rise = Geometry.LayerHeight;
		Lift->SetOpenings(LevelRoomPieces::GetOpenFaces(Layout, Lower), LevelRoomPieces::GetOpenFaces(Layout, Upper));
		Lift->FinishSpawning(Transform);
		Lifts.Add(Lift);
	}
}
