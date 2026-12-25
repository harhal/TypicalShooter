// Multi-tile structures in the built level (CoreEditor R5): the room style's structures are placed after the cores, their
// parts spawned on their cells facing their faces; their cells are taken (no point tile or cover there), the same again.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStructures.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"

namespace StructureTilesBuiltTest
{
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

	ALevelRoomsBuilder* Build(UWorld& World, ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->Rooms.Structures.Arena = 1.f;
		Builder->Rooms.Structures.MaxPerArena = 1;
		Builder->Rooms.Structures.Corridor = 0.f;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStructureTilesBuiltTest, "TypicalShooter.StructureTiles.Built", RunBuildTest::Flags)
bool FStructureTilesBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace StructureTilesBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	const ALevelStructureTileActor* Laser = GetDefault<ALevelTileTestLaser>();
	LevelBiomeTest::AddToStyle(LevelBiomeTest::GetArenaStyle(*Biome), ELevelTileRole::Structure, ALevelTileTestLaser::StaticClass());

	const ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	TestEqual(TEXT("The builder knows the styles' structures"), Builder->GetStructures().Num(), 1);
	const TArray<FLevelStructurePlacement>& Placements = Builder->GetStructurePlacements();
	TestTrue(TEXT("Arenas get the laser"), !Placements.IsEmpty());
	for (const FLevelStructurePlacement& Placement : Placements)
	{
		const FString What = FString::Printf(TEXT("Structure in block %d"), Placement.Block);
		TestTrue(What + TEXT(": in an arena"), Layout.Blocks[Placement.Block].IsArena());
		for (const FLevelStructurePartPlacement& Part : Laser->PlaceParts(Placement.Anchor, Placement.Rotation))
		{
			const FTransform Expected = ALevelStructureTileActor::GetPartTransform(Part, Builder->GetGeometry());
			TestEqual(What + TEXT(": a part on its cell, facing its face"), CountAt(*Fixture.World, Part.Prefab.Get(), Expected), 1);
		}
		for (const FLevelCell& Cell : Placement.GetTakenCells())
		{
			TestTrue(What + TEXT(": its cells are the structure's"), Builder->GetOccupancy().GetRole(Cell) == ELevelTileRole::Structure);
			TestFalse(What + TEXT(": no spawn tile there"), Builder->GetSpawnTileCells().Contains(Cell));
			TestFalse(What + TEXT(": no reward tile there"), Builder->GetRewardTileCells().Contains(Cell));
		}
		TestFalse(What + TEXT(": no core there"), Placement.GetTakenCells().ContainsByPredicate([&](const FLevelCell& Cell) { return Builder->IsCoreCell(Cell); }));
	}
	int32 Emitters = 0;
	for (TActorIterator<ALevelTileTestEmitter> It(Fixture.World); It; ++It)
	{
		++Emitters;
	}
	TestEqual(TEXT("An emitter per structure"), Emitters, Placements.Num());
	for (const FLevelCoverSpot& Spot : Layout.Covers)
	{
		TestFalse(TEXT("No cover on a structure cell"), LevelRooms::GetCoverCells(Spot).ContainsByPredicate([&](const FLevelCell& Cell)
		{
			return Builder->GetOccupancy().GetRole(Cell) == ELevelTileRole::Structure;
		}));
	}

	// Every machine builds the same (clients rebuild from the replicated build info the same way).
	const ALevelRoomsBuilder* Again = Build(*Fixture.World, Biome);
	TestEqual(TEXT("The same seed, the same structures"), Again->GetStructurePlacements().Num(), Placements.Num());
	for (int32 Index = 0; Index < FMath::Min(Placements.Num(), Again->GetStructurePlacements().Num()); ++Index)
	{
		TestTrue(TEXT("... at the same places"), Again->GetStructurePlacements()[Index].Anchor == Placements[Index].Anchor
			&& Again->GetStructurePlacements()[Index].Rotation == Placements[Index].Rotation);
	}
	return true;
}

#endif
