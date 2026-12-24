// A room's height comes from its style (BiomeSettings R10a): the plan picks a big arena's style entry first (weighted, as
// the biome lists them) and raises the arena as the style says — one layer, tall (air above) or two layers (terrace and
// ramp); where it does not fit the arena stays one layer. The builder's style pick follows the plan's entry.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

namespace LevelRoomsStyleHeightTest
{
	struct FCounts
	{
		int32 Arenas = 0;
		int32 Tall = 0;
		int32 TwoLayer = 0;
	};

	FCounts Generate(FAutomationTestBase& Test, const TArray<FLevelRoomHeightOption>& Heights)
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.BigArenaHeights = Heights;
		FCounts Counts;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRooms::Generate(Params, Seed, 10, Layout))
			{
				continue;
			}
			for (const int32 Arena : Layout.BigArenas)
			{
				const FLevelBlock& Block = Layout.Blocks[Arena];
				++Counts.Arenas;
				Counts.Tall += Block.IsTall() && Block.Ramps.IsEmpty() ? 1 : 0;
				Counts.TwoLayer += Block.Ramps.IsEmpty() ? 0 : 1;
				const FString Where = FString::Printf(TEXT("Seed %d, arena %d"), Seed, Arena);
				if (Heights.IsEmpty())
				{
					Test.TestEqual(Where + TEXT(": no options, no style entry"), Block.StyleEntry, int32(INDEX_NONE));
					continue;
				}
				if (!Test.TestTrue(Where + TEXT(": a style entry"), Heights.IsValidIndex(Block.StyleEntry)))
				{
					continue;
				}
				const ELevelRoomHeight Wanted = Heights[Block.StyleEntry].Height;
				Test.TestTrue(Where + TEXT(": ramps only for a two layer style"), Block.Ramps.IsEmpty() || Wanted == ELevelRoomHeight::TwoLayer);
				Test.TestTrue(Where + TEXT(": tall only for a tall / two layer style"), !Block.IsTall() || Wanted != ELevelRoomHeight::OneLayer);
			}
			for (const FLevelBlock& Block : Layout.Blocks)
			{
				Test.TestTrue(TEXT("Only big arenas rise"), (!Block.IsTall() && Block.Ramps.IsEmpty()) || Block.Kind == ELevelRoomKind::BigArena);
			}
		}
		Test.AddInfo(FString::Printf(TEXT("%d arenas: %d tall, %d two layer"), Counts.Arenas, Counts.Tall, Counts.TwoLayer));
		return Counts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStyleHeightTest, "TypicalShooter.LevelRooms.StyleHeight", LevelRoomsTest::Flags)
bool FLevelRoomsStyleHeightTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsStyleHeightTest;
	const FCounts None = Generate(*this, {});
	TestEqual(TEXT("No options: one layer"), None.Tall + None.TwoLayer, 0);
	const FCounts Flat = Generate(*this, {{ELevelRoomHeight::OneLayer, 1.f}});
	TestEqual(TEXT("One layer styles: one layer"), Flat.Tall + Flat.TwoLayer, 0);
	const FCounts Tall = Generate(*this, {{ELevelRoomHeight::Tall, 1.f}});
	TestTrue(TEXT("Tall styles: most arenas tall"), Tall.Tall * 2 >= Tall.Arenas && Tall.TwoLayer == 0);
	const FCounts Two = Generate(*this, {{ELevelRoomHeight::TwoLayer, 1.f}});
	TestTrue(TEXT("Two layer styles: most arenas over two layers"), Two.TwoLayer * 2 >= Two.Arenas && Two.Tall == 0);
	const FCounts Never = Generate(*this, {{ELevelRoomHeight::TwoLayer, 0.f}, {ELevelRoomHeight::OneLayer, 1.f}});
	TestEqual(TEXT("Weight 0 is never taken"), Never.TwoLayer, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsStyleHeightPickTest, "TypicalShooter.LevelRooms.StyleHeightPick", LevelRoomsTest::Flags)
bool FLevelRoomsStyleHeightPickTest::RunTest(const FString& Parameters)
{
	FLevelBiomeRooms Rooms;
	ULevelArenaStyle* Flat = LevelParamsTest::MakeStyle<ULevelArenaStyle>();
	ULevelArenaStyle* Tall = LevelParamsTest::MakeStyle<ULevelArenaStyle>();
	Tall->Height = ELevelRoomHeight::Tall;
	Rooms.BigArenaStyles.Add({Flat, 1.f});
	Rooms.BigArenaStyles.Add({Tall, 1.f});
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BigArenaHeights = LevelRoomStyles::GetHeightOptions(Rooms.BigArenaStyles);
	if (!TestEqual(TEXT("An option per entry"), Params.BigArenaHeights.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("... the style's height"), Params.BigArenaHeights[1].Height, ELevelRoomHeight::Tall);
	int32 TallArenas = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TArray<const ULevelRoomStyle*> Styles = LevelRoomStyles::Pick(Rooms, Layout);
		for (const int32 Arena : Layout.BigArenas)
		{
			TestTrue(TEXT("The arena gets the plan's style"), Styles[Arena] == Rooms.BigArenaStyles[Layout.Blocks[Arena].StyleEntry].Style);
			TestTrue(TEXT("A tall arena has the tall style"), !Layout.Blocks[Arena].IsTall() || Styles[Arena] == Tall);
			TallArenas += Layout.Blocks[Arena].IsTall() ? 1 : 0;
		}
	}
	TestTrue(TEXT("Some arenas are tall"), TallArenas > 0);
	return true;
}

#endif
