// ALevelRoomsBuilder: mechanisms (LevelRooms R12).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Tiles/LevelTile.h"

UClass* ALevelRoomsBuilder::PickMechanismTile(const int32 Index)
{
	return PickActorTile(ELevelTileRole::Mechanism, GetRoomStyle(Layout.GetBlockAt(Layout.Mechanisms[Index].Cell)), Index);
}

void ALevelRoomsBuilder::ReadMechanismResources()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		if (const UClass* Class = PickMechanismTile(Index))
		{
			Layout.Mechanisms[Index].Resource = Class->GetDefaultObject<ALevelMechanism>()->Resource;
		}
	}
}

void ALevelRoomsBuilder::SetUpMechanisms()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		Mechanisms.Add(SpawnMechanism(Index));
	}
}

ALevelMechanism* ALevelRoomsBuilder::SpawnMechanism(const int32 Index)
{
	UClass* Class = PickMechanismTile(Index);
	if (!Class)
	{
		return nullptr;
	}
	const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
	FVector Location = Geometry.GetCellLocation(Spot.Cell);
	if (Layout.Doors.IsValidIndex(Spot.Door))
	{
		const FLevelDoor& Door = Layout.Doors[Spot.Door];
		const ELevelCellDir Towards = Door.Cell == Spot.Cell ? Door.Dir : LevelCells::Opposite(Door.Dir);
		const FRotator Facing(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Towards)), 0.f);
		Location += Facing.Vector() * (Geometry.TileSize * MechanismOffsetShare);
	}
	const FTransform Transform(Location);
	ALevelMechanism* Mechanism = GetWorld()->SpawnActorDeferred<ALevelMechanism>(Class, Transform, this);
	Mechanism->FinishSpawning(Transform);
	Mechanism->GetActiveChangedDelegate().AddUObject(this, &ALevelRoomsBuilder::OnMechanismChanged);
	return Mechanism;
}

void ALevelRoomsBuilder::OnMechanismChanged(ALevelMechanism* Mechanism)
{
	const int32 Index = Mechanisms.IndexOfByKey(Mechanism);
	if (!Mechanism->IsActive() || !Layout.Mechanisms.IsValidIndex(Index))
	{
		return;
	}
	const int32 Door = Layout.Mechanisms[Index].Door;
	if (Doors.IsValidIndex(Door) && IsValid(Doors[Door]))
	{
		Doors[Door]->Unseal();
	}
}
