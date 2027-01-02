// Recycling stations by the arenas (ServiceRobots R6): one of each kind the encounter asks for, in the slot of the corner chamfer
// nearest on foot.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStations.h"
#include "LevelGen/Rooms/LevelRoomWalk.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelRoomsTestFixture.h"
#include "Recycling/RecyclingStationType.h"
#include "ShootingTestFixture.h"
#include "TestStations.h"
#include "EngineUtils.h"

namespace LevelRoomsStationsTest
{
	ULevelSlotObject* MakeStation(const URecyclingStationType* Type, UClass* Class)
	{
		Class->GetDefaultObject<ARecyclingStation>()->Type = Type;
		return LevelBiomeTest::MakeSlotObject(ELevelSlotKind::Station, Class);
	}

	/** Every arena asks for a Scrap station; the set has a chamfer for it and stations of two kinds. */
	ULevelBiome* MakeBiome(const URecyclingStationType* Scrap)
	{
		ULevelTileSet* Set = LevelBiomeTest::MakeSet({}, {LevelBiomeTest::MakeTile(ELevelTileRole::ChamferCorner, TSoftClassPtr<ALevelTileActor>(ATestStationChamfer::StaticClass()))});
		Set->SlotObjects.RemoveAll([](const FLevelSlotObjectEntry& Entry) { return Entry.Object->Kind == ELevelSlotKind::Station; });
		Set->AddSlotObject(MakeStation(NewObject<URecyclingStationType>(), ATestOtherStation::StaticClass()));
		Set->AddSlotObject(MakeStation(Scrap, ATestScrapStation::StaticClass()));
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome(Set);
		ULevelEncounter* Encounter = LevelParamsTest::MakeEncounter();
		Encounter->Stations = {Scrap};
		LevelBiomeTest::GetArenaStyle(*Biome).Encounter = Encounter;
		return Biome;
	}

	template <typename T>
	TArray<T*> Find(const ShootingTest::FWorldFixture& F)
	{
		TArray<T*> Found;
		for (TActorIterator<T> It(F.World); It; ++It)
		{
			Found.Add(*It);
		}
		return Found;
	}

	bool IsSuitable(const FLevelRoomPiece& Piece)
	{
		return Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Chamfer.Kind == ELevelChamferKind::Corner && Piece.Layers == 1 && !Piece.bStation;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStationsPlaceTest, "TypicalShooter.LevelRooms.Stations.Place", LevelRoomsTest::Flags)
bool FLevelRoomsStationsPlaceTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStationsTest;
	const ULevelBiome* Biome = MakeBiome(NewObject<URecyclingStationType>());
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	int32 Arenas = 0;
	int32 Near = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 8, Layout))
		{
			continue;
		}
		const FString Where = FString::Printf(TEXT("Seed %d: "), Seed);
		TArray<TObjectPtr<const ULevelRoomStyle>> Styles;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			const ULevelRoomStyle* Style = Biome->Rooms.CorridorStyle;
			if (Block.IsArena())
			{
				Style = Block.Kind == ELevelRoomKind::BossArena ? static_cast<const ULevelRoomStyle*>(Biome->Rooms.BossArenaStyle) : Biome->Rooms.BigArenaStyles[0].Style;
			}
			Styles.Add(Style);
		}
		TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		const FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
		const TArray<FLevelStationSpot> Spots = LevelRoomStations::Place(Layout, Styles, Occupancy, Geometry, Pieces);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const bool bWanted = Layout.Blocks[Block].IsArena() && Layout.Blocks[Block].Kind != ELevelRoomKind::BossArena;
			Arenas += bWanted ? 1 : 0;
			TestEqual(Where + TEXT("one for every arena that asks, of any size"), Spots.FilterByPredicate([Block](const FLevelStationSpot& Spot) { return Spot.Arena == Block; }).Num(), bWanted ? 1 : 0);
		}
		TestEqual(Where + TEXT("each in a chamfer of its own"), Pieces.FilterByPredicate([](const FLevelRoomPiece& Piece) { return Piece.bStation; }).Num(), Spots.Num());
		for (const FLevelStationSpot& Spot : Spots)
		{
			const FLevelRoomPiece& Piece = Pieces[Spot.Piece];
			TestTrue(Where + TEXT("a corner chamfer, not over stairs"), Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Chamfer.Kind == ELevelChamferKind::Corner
				&& Piece.Layers == 1 && !Layout.IsStairCell(Piece.Cell));
			const TMap<FLevelCell, int32> Steps = LevelRoomWalk::GetSteps(Layout, Layout.Blocks[Spot.Arena].Cells);
			if (!TestTrue(Where + TEXT("one can walk there from the arena"), Steps.Contains(Piece.Cell)))
			{
				continue;
			}
			Near += Steps[Piece.Cell] == 1 ? 1 : 0;
			TestFalse(Where + TEXT("no nearer chamfer is free"), Pieces.ContainsByPredicate([&](const FLevelRoomPiece& Other)
			{
				const int32* Away = IsSuitable(Other) && Occupancy.IsFree(Other.Cell) ? Steps.Find(Other.Cell) : nullptr;
				return Away && *Away < Steps[Piece.Cell];
			}));
			TestTrue(Where + TEXT("the robot's way into it is from the chamfer's cell"), Geometry.FindCell(Spot.Place.TransformPosition(FVector(150.0, 0.0, 1.0))) == Piece.Cell);
		}
	}
	TestTrue(FString::Printf(TEXT("Most stand right behind the arena's door: %d of %d"), Near, Arenas), Arenas > 0 && Near * 2 > Arenas);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStationsBuiltTest, "TypicalShooter.LevelRooms.Stations.Built", LevelRoomsTest::Flags)
bool FLevelRoomsStationsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStationsTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = MakeBiome(NewObject<URecyclingStationType>());
	Builder->Seed = 7;
	Builder->bGenerateOnBeginPlay = false;
	Builder->FinishSpawning(FTransform::Identity);

	TestTrue(TEXT("Built"), Builder->GenerateAndBuild(7));
	const TArray<ATestStationChamfer*> Chamfers = Find<ATestStationChamfer>(Fixture);
	const TArray<ATestScrapStation*> Stations = Find<ATestScrapStation>(Fixture);
	const int32 First = Stations.Num();
	TestTrue(TEXT("The arenas that ask for stations have them"), First > 0);
	TestEqual(TEXT("... one in every chamfer made for it, no other chamfer has such a slot"), First, Chamfers.Num());
	TestEqual(TEXT("... of no other kind"), Find<ATestOtherStation>(Fixture).Num(), 0);
	for (const ATestStationChamfer* Chamfer : Chamfers)
	{
		const FTransform Place = FTransform(ATestStationChamfer::GetSlotPlace()) * Chamfer->GetActorTransform();
		TestTrue(TEXT("It stands in the chamfer's slot, turned with it"), Stations.ContainsByPredicate([&Place](const ATestScrapStation* Station)
		{
			return Station->GetActorTransform().Equals(Place, 0.1);
		}));
	}
	TestTrue(TEXT("Built again"), Builder->GenerateAndBuild(7));
	TestEqual(TEXT("The old ones are gone"), Find<ATestScrapStation>(Fixture).Num(), First);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStationsValidationTest, "TypicalShooter.LevelRooms.Stations.Validation", LevelRoomsTest::Flags)
bool FLevelRoomsStationsValidationTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStationsTest;
	URecyclingStationType* Scrap = NewObject<URecyclingStationType>();
	const ULevelBiome* Biome = MakeBiome(Scrap);
	const auto HasError = [Biome](const TCHAR* Text)
	{
		return LevelTileValidation::CheckBiome(*Biome).ContainsByPredicate([Text](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(Text);
		});
	};
	TestFalse(TEXT("The corridors have a chamfer and a station"), HasError(TEXT("Station slot")));
	ULevelCorridorStyle& Corridor = LevelBiomeTest::GetCorridorStyle(*Biome);
	LevelBiomeTest::ReplaceSlotObject(Corridor, ELevelSlotKind::Station, ATestOtherStation::StaticClass());
	TestTrue(TEXT("A station of another kind does not do"), HasError(TEXT("no Station slot object")));
	LevelBiomeTest::ReplaceTile(Corridor, ELevelTileRole::ChamferCorner, ALevelTileTestPiece::StaticClass());
	TestTrue(TEXT("No chamfer with a slot for it"), HasError(TEXT("no ChamferCorner tile with a Station slot")));
	const_cast<ULevelEncounter*>(LevelBiomeTest::GetArenaStyle(*Biome).Encounter.Get())->Stations.Reset();
	TestFalse(TEXT("No arena asks for one: none needed"), HasError(TEXT("Station slot")));
	return true;
}

#endif
