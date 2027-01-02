// Recycling stations on the arenas (ServiceRobots R6): one of each the encounter asks for, by a wall, in nobody's way.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStations.h"
#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"

namespace LevelRoomsStationsTest
{
	/** One station for every block: corridors and shops get none all the same. */
	TArray<TArray<TSubclassOf<AActor>>> OneEach(const FLevelRoomLayout& Layout)
	{
		TArray<TArray<TSubclassOf<AActor>>> Wanted;
		Wanted.Init({ATargetPoint::StaticClass()}, Layout.Blocks.Num());
		return Wanted;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStationsPlaceTest, "TypicalShooter.LevelRooms.Stations.Place", LevelRoomsTest::Flags)
bool FLevelRoomsStationsPlaceTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStationsTest;
	constexpr int32 EnoughCells = 6;
	int32 Small = 0;
	int32 SmallWithout = 0;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 8, Layout))
		{
			continue;
		}
		FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
		const TArray<FLevelStationSpot> Spots = LevelRoomStations::Place(Layout, OneEach(Layout), Occupancy);
		const FString Where = FString::Printf(TEXT("Seed %d: "), Seed);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const bool bHas = Spots.ContainsByPredicate([&Layout, Block](const FLevelStationSpot& Spot) { return Layout.GetBlockAt(Spot.Cell) == Block; });
			Small += Layout.Blocks[Block].IsArena() && Layout.Blocks[Block].Cells.Num() < EnoughCells ? 1 : 0;
			SmallWithout += Layout.Blocks[Block].IsArena() && Layout.Blocks[Block].Cells.Num() < EnoughCells && !bHas ? 1 : 0;
			TestTrue(Where + TEXT("one on every arena but the tiniest"), bHas || !Layout.Blocks[Block].IsArena() || Layout.Blocks[Block].Cells.Num() < EnoughCells);
		}
		LevelRooms::PlaceCover(Layout, Params.Cover, Occupancy);
		const TSet<FLevelCell> KeptClear = LevelRooms::GetCellsKeptClear(Layout, false);
		for (const FLevelStationSpot& Spot : Spots)
		{
			const int32 Block = Layout.GetBlockAt(Spot.Cell);
			TestTrue(Where + TEXT("on an arena"), Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena());
			TestFalse(Where + TEXT("not at a reward, mechanism or ramp"), KeptClear.Contains(Spot.Cell));
			TestFalse(Where + TEXT("no cover in its cell"), Layout.Covers.ContainsByPredicate([&Spot](const FLevelCoverSpot& Cover) { return Cover.Cell == Spot.Cell; }));
			const FLevelRoomGeometry Geometry{800.f, 600.f};
			const FVector Step = 800.0 * FRotator(0.0, Spot.Yaw, 0.0).Vector();
			const FVector Floor = Geometry.GetCellLocation(Spot.Cell) + FVector(0.0, 0.0, 1.0);
			TestEqual(Where + TEXT("the arena before it"), Layout.GetBlockAt(Geometry.FindCell(Floor + Step)), Block);
			TestNotEqual(Where + TEXT("a wall behind it"), Layout.GetBlockAt(Geometry.FindCell(Floor - Step)), Block);
		}
	}
	TestTrue(FString::Printf(TEXT("Most tiny arenas have one too: %d of %d without"), SmallWithout, Small), SmallWithout * 4 < Small);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStationsBuiltTest, "TypicalShooter.LevelRooms.Stations.Built", LevelRoomsTest::Flags)
bool FLevelRoomsStationsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStationsTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = Biome;
	Builder->Seed = 7;
	Builder->bGenerateOnBeginPlay = false;
	Builder->FinishSpawning(FTransform::Identity);
	ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
	Encounter->Stations = {ATargetPoint::StaticClass()};
	for (const FLevelArenaStyleEntry& Entry : Biome->Rooms.BigArenaStyles)
	{
		const_cast<ULevelArenaStyle*>(Entry.Style.Get())->Encounter = Encounter;
	}
	const auto Count = [&Fixture]
	{
		int32 Stations = 0;
		for (TActorIterator<ATargetPoint> It(Fixture.World); It; ++It)
		{
			++Stations;
		}
		return Stations;
	};
	TestTrue(TEXT("Built"), Builder->GenerateAndBuild(7));
	const int32 First = Count();
	TestTrue(TEXT("Stations stand on the arenas whose encounter asks for them"), First > 0);
	TestTrue(TEXT("Built again"), Builder->GenerateAndBuild(7));
	TestEqual(TEXT("The old ones are gone"), Count(), First);
	return true;
}

#endif
