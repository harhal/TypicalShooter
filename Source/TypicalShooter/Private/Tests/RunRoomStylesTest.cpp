// Room styles (LevelGenerationRules A9): a style per room of every kind but corridors / elevators, picked by the seed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

namespace RunRoomStylesTest
{
	FLevelArenaStyleEntry Entry(const ULevelArenaStyle* Style, const float Weight = 1.f)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		Result.Weight = Weight;
		return Result;
	}

	/** Styles of one kind of room: two picked, one never (weight 0). */
	struct FKindStyles
	{
		ULevelArenaStyle* A = NewObject<ULevelArenaStyle>();
		ULevelArenaStyle* B = NewObject<ULevelArenaStyle>();
		ULevelArenaStyle* Never = NewObject<ULevelArenaStyle>();
		TArray<FLevelArenaStyleEntry> Entries() const { return {Entry(A), Entry(B), Entry(Never, 0.f)}; }
		bool Has(const ULevelArenaStyle* Style) const { return Style == A || Style == B; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesPickTest, "TypicalShooter.Run.RoomStyles.Pick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunRoomStylesPickTest::RunTest(const FString& Parameters)
{
	using namespace RunRoomStylesTest;
	const FKindStyles Big, Small, Normal, Shop, Reward;
	FLevelRoomsBiome Biome;
	Biome.BigArenaStyles = Big.Entries();
	Biome.SmallArenaStyles = Small.Entries();
	Biome.NormalRoomStyles = Normal.Entries();
	Biome.ShopStyles = Shop.Entries();
	Biome.RewardRoomStyles = Reward.Entries();
	FLevelRoomsBiome ArenasOnly;
	ArenasOnly.BigArenaStyles = Biome.BigArenaStyles;
	ArenasOnly.SmallArenaStyles = Biome.SmallArenaStyles;

	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	TMap<ELevelRoomKind, int32> Styled;
	TSet<const ULevelArenaStyle*> Seen;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 20, Layout))
		{
			continue;
		}
		const TArray<const ULevelArenaStyle*> Styles = LevelRoomStyles::Pick(Biome, Layout);
		if (!TestEqual(TEXT("A style per block"), Styles.Num(), Layout.Blocks.Num()))
		{
			return false;
		}
		TestTrue(TEXT("The same pick every time"), Styles == LevelRoomStyles::Pick(Biome, Layout));
		const TArray<const ULevelArenaStyle*> ArenaStyles = LevelRoomStyles::Pick(ArenasOnly, Layout);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
			const ULevelArenaStyle* Style = Styles[Block];
			Seen.Add(Style);
			switch (Kind)
			{
			case ELevelRoomKind::BigArena: TestTrue(TEXT("A big arena's style"), Big.Has(Style)); break;
			case ELevelRoomKind::SmallArena: TestTrue(TEXT("A small arena's style"), Small.Has(Style)); break;
			case ELevelRoomKind::Normal: TestTrue(TEXT("A normal room's style"), Normal.Has(Style)); break;
			case ELevelRoomKind::Shop: TestTrue(TEXT("A shop's style"), Shop.Has(Style)); break;
			case ELevelRoomKind::Secret: TestTrue(TEXT("A reward room's style"), Reward.Has(Style)); break;
			default: TestNull(TEXT("Corridors and elevators keep the biome's look"), Style); break;
			}
			if (Style)
			{
				Styled.FindOrAdd(Kind)++;
			}
			// Arenas pick as before, whatever the other rooms' lists.
			TestEqual(TEXT("An arena's pick does not depend on the other rooms"), ArenaStyles[Block], Layout.Blocks[Block].IsArena() ? Style : nullptr);
		}
	}
	for (const ELevelRoomKind Kind : {ELevelRoomKind::BigArena, ELevelRoomKind::Normal, ELevelRoomKind::Shop, ELevelRoomKind::Secret})
	{
		TestTrue(FString::Printf(TEXT("Rooms of kind %d got styles"), int32(Kind)), Styled.FindRef(Kind) > 0);
	}
	TestTrue(TEXT("Both weighted styles of a kind appear"), Seen.Contains(Normal.A) && Seen.Contains(Normal.B));
	for (const FKindStyles* Kind : {&Big, &Small, &Normal, &Shop, &Reward})
	{
		TestFalse(TEXT("A zero weight style never"), Seen.Contains(Kind->Never));
	}
	return true;
}

#endif
