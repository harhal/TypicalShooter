// Room cores in the built level (LevelGenerationRules B2, B3, B5): spawned on their anchor cell, turned with their
// footprint; a room takes only the cores of its style's tile set; no cover on their cells.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelCoresBuiltTest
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresBuiltTest, "TypicalShooter.LevelCores.Built", RunBuildTest::Flags)
bool FLevelCoresBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace LevelCoresBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	// The big arenas' own style lists the hall; the shop style the counter; the small arenas' style none.
	ULevelArenaStyle* HallStyle = DuplicateObject<ULevelArenaStyle>(&LevelBiomeTest::GetArenaStyle(*Biome), Biome);
	FLevelArenaStyleEntry Entry;
	Entry.Style = HallStyle;
	Biome->Rooms.BigArenaStyles = {Entry};
	const UClass* Hall = ALevelTileTestHallCore::StaticClass();
	const UClass* Counter = ALevelTileTestDoorCore::StaticClass();
	LevelBiomeTest::AddToStyle(*HallStyle, ELevelTileRole::Core, ALevelTileTestHallCore::StaticClass());
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetShopStyle(*Biome), ELevelTileRole::Shop, ALevelTileTestDoorCore::StaticClass());

	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = Biome;
	Builder->Seed = 7;
	Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
	Builder->FinishSpawning(FTransform::Identity);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	TestEqual(TEXT("The builder knows the styles' cores, the boss arena's too"), Builder->GetCores().Num(), 3);
	int32 Halls = 0;
	int32 Counters = 0;
	for (const FLevelCorePlacement& Placement : Builder->GetCorePlacements())
	{
		if (Builder->GetLayout().Blocks[Placement.Block].Kind == ELevelRoomKind::BossArena)
		{
			continue; // its core is its shape: ArenaCores.BossArena
		}
		UClass* Core = Builder->GetCores()[Placement.Core]->GetClass();
		const FString What = FString::Printf(TEXT("Core in block %d"), Placement.Block);
		const FRotator Yaw(0.f, FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(Placement.Rotation)), 0.f);
		const FTransform Expected(Yaw, Builder->GetGeometry().GetCellLocation(Placement.Anchor));
		TestEqual(What + TEXT(": its prefab stands on the anchor cell, turned"), CountAt(*Fixture.World, Core, Expected), 1);
		Halls += Core == Hall ? 1 : 0;
		Counters += Core == Counter ? 1 : 0;
		const ELevelRoomKind Kind = Layout.Blocks[Placement.Block].Kind;
		TestTrue(What + TEXT(": only from its style's set"), Core == Hall ? Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::BossArena : Kind == ELevelRoomKind::Shop);
		for (const FLevelCell& Cell : Placement.Cells)
		{
			TestTrue(What + TEXT(": a core cell"), Builder->IsCoreCell(Cell));
		}
	}
	TestTrue(TEXT("Halls in the big arenas"), Halls > 0);
	TestEqual(TEXT("The counter in the shop"), Counters, 1);
	int32 Built = 0;
	for (TActorIterator<ALevelTileTestHallCore> It(Fixture.World); It; ++It)
	{
		++Built;
	}
	TestEqual(TEXT("A hall prefab per hall"), Built, Halls);

	for (const FLevelCoverSpot& Spot : Layout.Covers)
	{
		TestFalse(TEXT("No cover on a core cell"), LevelRooms::GetCoverCells(Spot).ContainsByPredicate([&](const FLevelCell& Cell) { return Builder->IsCoreCell(Cell); }));
	}
	return true;
}

#endif
