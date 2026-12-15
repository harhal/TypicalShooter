// ALevelRoomsBuilder: lifts in the lift shafts (LevelStructures R2a).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

void ALevelRoomsBuilder::SetUpLifts()
{
	const ULevelCorridorStyle* Style = Biome->Rooms.CorridorStyle;
	UClass* Class = Style ? Style->LiftClass.LoadSynchronous() : nullptr;
	Class = Class ? Class : ALevelLift::StaticClass();
	for (const FLevelDoor& Door : Layout.Doors)
	{
		if (!Door.bLift)
		{
			continue;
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
