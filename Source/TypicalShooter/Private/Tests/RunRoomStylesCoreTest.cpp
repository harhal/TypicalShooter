// A room with a core takes its style from the core (LevelGenerationRules B3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelCoreTile.h"

namespace RunRoomStylesCoreTest
{
	FLevelArenaStyleEntry Entry(const ULevelArenaStyle* Style)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		return Result;
	}

	FLevelCoreStyle CoreStyle(const ULevelArenaStyle* Style, const float Weight)
	{
		FLevelCoreStyle Result;
		Result.Style = Style;
		Result.Weight = Weight;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesFromCoreTest, "TypicalShooter.Run.RoomStyles.FromCore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunRoomStylesFromCoreTest::RunTest(const FString& Parameters)
{
	using namespace RunRoomStylesCoreTest;
	const ULevelArenaStyle* BiomeStyle = NewObject<ULevelArenaStyle>();
	const ULevelArenaStyle* CoreA = NewObject<ULevelArenaStyle>();
	const ULevelArenaStyle* CoreB = NewObject<ULevelArenaStyle>();
	const ULevelArenaStyle* Never = NewObject<ULevelArenaStyle>();
	FLevelRoomsBiome Biome;
	for (TArray<FLevelArenaStyleEntry>* List : {&Biome.BigArenaStyles, &Biome.SmallArenaStyles, &Biome.NormalRoomStyles, &Biome.ShopStyles, &Biome.RewardRoomStyles})
	{
		List->Add(Entry(BiomeStyle));
	}

	// Big arenas: a core with two styles and one never picked; shops: a core without styles; nothing else has cores.
	ULevelCoreTile* Hall = NewObject<ULevelCoreTile>();
	Hall->RoomKinds = {ELevelRoomKind::BigArena};
	Hall->Styles = {CoreStyle(CoreA, 1.f), CoreStyle(CoreB, 1.f), CoreStyle(Never, 0.f)};
	ULevelCoreTile* Counter = NewObject<ULevelCoreTile>();
	Counter->RoomKinds = {ELevelRoomKind::Shop};
	Counter->bAllowsDoorCells = true;
	const TArray<const ULevelCoreTile*> Cores = {Hall, Counter};

	TSet<const ULevelArenaStyle*> FromCores;
	int32 CoreRooms = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 20, Layout))
		{
			continue;
		}
		const TArray<FLevelCorePlacement> Placements = LevelRoomCores::Place(Layout, Cores, FLevelCoreChances::All(1.f), Seed);
		const TArray<const ULevelCoreTile*> BlockCores = LevelRoomCores::GetBlockCores(Placements, Cores, Layout.Blocks.Num());
		const TArray<const ULevelArenaStyle*> Plain = LevelRoomStyles::Pick(Biome, Layout);
		const TArray<const ULevelArenaStyle*> Styles = LevelRoomStyles::Pick(Biome, Layout, BlockCores);
		TestTrue(FString::Printf(TEXT("Seed %d: no cores = the plain pick"), Seed), LevelRoomStyles::Pick(Biome, Layout, {}) == Plain);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const FString What = FString::Printf(TEXT("Seed %d block %d"), Seed, Block);
			if (BlockCores[Block] == Hall)
			{
				++CoreRooms;
				FromCores.Add(Styles[Block]);
				TestTrue(What + TEXT(": a hall's room takes a style of the hall"), Styles[Block] == CoreA || Styles[Block] == CoreB);
			}
			else
			{
				TestTrue(What + TEXT(": without a core (or a core without styles) the biome's pick"), Styles[Block] == Plain[Block]);
			}
		}
		TestTrue(FString::Printf(TEXT("Seed %d: same pick again"), Seed), LevelRoomStyles::Pick(Biome, Layout, BlockCores) == Styles);
	}
	TestTrue(TEXT("Halls were placed"), CoreRooms > 0);
	TestTrue(TEXT("Both core styles occur"), FromCores.Contains(CoreA) && FromCores.Contains(CoreB));
	TestFalse(TEXT("A core style of weight 0 never"), FromCores.Contains(Never));
	return true;
}

#endif
