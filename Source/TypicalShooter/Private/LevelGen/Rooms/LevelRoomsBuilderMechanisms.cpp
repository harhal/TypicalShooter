// ALevelRoomsBuilder: mechanisms and their keys (LevelRooms R12, R17).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "InventoryItemManifest.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceItems.h"

namespace LevelRoomsBuilderImpl
{
	/** An item a mechanism needing Resource takes; none for resources that are not items. */
	bool MakeKey(const EPowerSourceRefill Resource, FInventoryItemManifest& OutKey)
	{
		switch (Resource)
		{
		case EPowerSourceRefill::Soul: OutKey = PowerSourceItems::MakeSoul(); return true;
		case EPowerSourceRefill::Battery: OutKey = PowerSourceItems::MakeBattery(); return true;
		default: return false;
		}
	}
}

void ALevelRoomsBuilder::SetUpMechanisms()
{
	TMap<int32, int32> KeysPerBlock;
	for (const FLevelMechanismSpot& Spot : Layout.Mechanisms)
	{
		ALevelMechanism* Mechanism = SpawnMechanism(Spot);
		Mechanisms.Add(Mechanism);
		AItemsContainer* Key = nullptr;
		if (Mechanism && Layout.Blocks.IsValidIndex(Spot.KeyBlock))
		{
			int32& KeysInBlock = KeysPerBlock.FindOrAdd(Spot.KeyBlock);
			Key = SpawnKeyContainer(Spot, *Mechanism, KeysInBlock++);
		}
		KeyContainers.Add(Key);
	}
}

ALevelMechanism* ALevelRoomsBuilder::SpawnMechanism(const FLevelMechanismSpot& Spot)
{
	FVector Location = Geometry.GetCellLocation(Spot.Cell);
	if (Layout.Doors.IsValidIndex(Spot.Door))
	{
		const FLevelDoor& Door = Layout.Doors[Spot.Door];
		const ELevelCellDir Towards = Door.Cell == Spot.Cell ? Door.Dir : LevelCells::Opposite(Door.Dir);
		const FRotator Facing(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Towards)), 0.f);
		Location += Facing.Vector() * (Geometry.TileSize * MechanismOffsetShare);
	}
	UClass* Class = GetDefault<ULevelGenSettings>()->MechanismClass.LoadSynchronous();
	Class = Class ? Class : ALevelMechanism::StaticClass();
	const FTransform Transform(Location);
	ALevelMechanism* Mechanism = GetWorld()->SpawnActorDeferred<ALevelMechanism>(Class, Transform, this);
	Mechanism->FinishSpawning(Transform);
	Mechanism->GetActiveChangedDelegate().AddUObject(this, &ALevelRoomsBuilder::OnMechanismChanged);
	return Mechanism;
}

AItemsContainer* ALevelRoomsBuilder::SpawnKeyContainer(const FLevelMechanismSpot& Spot, const ALevelMechanism& Mechanism, const int32 KeysInBlock)
{
	FInventoryItemManifest Key;
	if (!LevelRoomsBuilderImpl::MakeKey(Mechanism.Resource, Key))
	{
		return nullptr;
	}
	const TArray<FLevelCell>& Cells = Layout.Blocks[Spot.KeyBlock].Cells;
	const FLevelCell& Cell = Cells[KeysInBlock % Cells.Num()];
	const FTransform Transform(Geometry.GetCellLocation(Cell) + FVector(KeySpacing * (KeysInBlock / Cells.Num()), 0.f, 0.f));
	AItemsContainer* Container = GetWorld()->SpawnActorDeferred<AItemsContainer>(AItemsContainer::StaticClass(), Transform, this);
	Container->DisplayName = NSLOCTEXT("TypicalShooter", "LevelRoomsKeyCache", "Cache");
	for (int32 Index = 0; Index < Mechanism.ResourceCount; ++Index)
	{
		Container->ItemsManifest.Add(FInstancedStruct::Make(Key));
	}
	Container->FinishSpawning(Transform);
	return Container;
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
