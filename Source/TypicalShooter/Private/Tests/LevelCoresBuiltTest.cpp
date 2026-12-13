// Room cores in the built level (LevelGenerationRules B2, B3, B5): spawned on their anchor cell, turned with their
// footprint; their rooms take the core's style; no cover and no decor on their cells.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "Engine/DecalActor.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Note.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelCoresBuiltTest
{
	ULevelCoreTile* MakeCore(UObject* Outer, const ELevelRoomKind Kind, UClass* Prefab, const TArray<FHhAxialCoord>& Footprint, const bool bDoors)
	{
		ULevelCoreTile* Core = NewObject<ULevelCoreTile>(Outer);
		Core->RoomKinds = {Kind};
		Core->Prefab = Prefab;
		Core->Footprint = Footprint;
		Core->bAllowsDoorCells = bDoors;
		return Core;
	}

	int32 CountAt(UWorld& World, UClass* Class, const FTransform& Expected)
	{
		int32 Count = 0;
		for (TActorIterator<AActor> It(&World, Class); It; ++It)
		{
			Count += It->GetActorLocation().Equals(Expected.GetLocation(), 1.0)
				&& FMath::IsNearlyEqual(FRotator::NormalizeAxis(It->GetActorRotation().Yaw - Expected.Rotator().Yaw), 0.0, 0.5) ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresBuiltTest, "TypicalShooter.LevelCores.Built", RunBuildTest::Flags)
bool FLevelCoresBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace LevelCoresBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	ULevelArenaStyle* HallStyle = NewObject<ULevelArenaStyle>(Biome);
	HallStyle->MinDecorPerCell = HallStyle->MaxDecorPerCell = 6;
	FLevelArenaStyleEntry Entry;
	Entry.Style = HallStyle;
	Biome->Rooms.BigArenaStyles = {Entry};
	ULevelTileSet* Tiles = NewObject<ULevelTileSet>(Biome);
	ULevelTile* Decor = NewObject<ULevelTile>(Tiles);
	Decor->Role = ELevelTileRole::Decor;
	Decor->Prefab = ANote::StaticClass();
	ULevelCoreTile* Hall = MakeCore(Tiles, ELevelRoomKind::BigArena, ADecalActor::StaticClass(), {FHhAxialCoord(0, 0), FHhAxialCoord(1, 0)}, false);
	Hall->Styles = {{HallStyle, 1.f}};
	ULevelCoreTile* Counter = MakeCore(Tiles, ELevelRoomKind::Shop, AExponentialHeightFog::StaticClass(), {}, true);
	Tiles->Tiles = {Decor, Hall, Counter};
	Biome->Rooms.TileSet = Tiles;

	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Seed = 7;
	Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
	Builder->FinishSpawning(FTransform::Identity);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	TestEqual(TEXT("The builder knows the set's cores"), Builder->GetCores().Num(), 2);
	int32 Halls = 0;
	int32 Counters = 0;
	for (const FLevelCorePlacement& Placement : Builder->GetCorePlacements())
	{
		const ULevelCoreTile* Core = Builder->GetCores()[Placement.Core];
		const FString What = FString::Printf(TEXT("Core in block %d"), Placement.Block);
		const FRotator Yaw(0.f, FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(Placement.Rotation)), 0.f);
		const FTransform Expected(Yaw, Builder->GetGeometry().GetCellLocation(Placement.Anchor));
		TestEqual(What + TEXT(": its prefab stands on the anchor cell, turned"), CountAt(*Fixture.World, Core->Prefab.Get(), Expected), 1);
		Halls += Core == Hall ? 1 : 0;
		Counters += Core == Counter ? 1 : 0;
		for (const FLevelCell& Cell : Placement.Cells)
		{
			TestTrue(What + TEXT(": a core cell"), Builder->IsCoreCell(Cell));
		}
	}
	TestTrue(TEXT("Halls in the big arenas"), Halls > 0);
	TestEqual(TEXT("The counter in the shop"), Counters, 1);
	int32 Decals = 0;
	for (TActorIterator<ADecalActor> It(Fixture.World); It; ++It)
	{
		++Decals;
	}
	TestEqual(TEXT("A hall prefab per hall"), Decals, Halls);

	for (const FLevelCoverSpot& Spot : Layout.Covers)
	{
		const TArray<FLevelCell> Touched = {Spot.Cell, LevelCells::GetNeighbor(Spot.Cell, Spot.Dir)};
		TestFalse(TEXT("No cover on a core cell"), Builder->IsCoreCell(Spot.Cell) || (!Spot.bCentre && Builder->IsCoreCell(Touched[1])));
	}
	// Decor fills every free arena wall, but none of a core's cells.
	int32 DecorOnCores = 0;
	int32 DecorPieces = 0;
	for (TActorIterator<ANote> It(Fixture.World); It; ++It)
	{
		++DecorPieces;
		DecorOnCores += Builder->IsCoreCell(Builder->GetGeometry().FindCell(It->GetActorLocation() + FVector(0.0, 0.0, 1.0))) ? 1 : 0;
	}
	TestTrue(TEXT("Arenas have decor"), DecorPieces > 0);
	TestEqual(TEXT("No decor on core cells"), DecorOnCores, 0);
	return true;
}

#endif
