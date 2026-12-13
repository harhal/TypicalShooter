// ALevelRoomsBuilder: the cabs of the elevator shafts (LevelGenerationRules A2).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/Rooms/LevelElevatorCab.h"

void ALevelRoomsBuilder::SetUpElevatorCabs()
{
	for (const int32 Shaft : {Layout.Entrance, Layout.MainExit})
	{
		if (!Layout.Blocks.IsValidIndex(Shaft))
		{
			continue;
		}
		const FTransform Transform(Geometry.GetCellLocation(Layout.GetElevatorCell(Shaft)));
		ALevelElevatorCab* Cab = GetWorld()->SpawnActorDeferred<ALevelElevatorCab>(ALevelElevatorCab::StaticClass(), Transform, this);
		Cab->TileSize = Geometry.TileSize;
		Cab->FinishSpawning(Transform);
		ElevatorCabs.Add(Cab);
	}
}
