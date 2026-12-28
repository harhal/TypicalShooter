// Room styles (LevelGenerationRules A9, BiomeSettings R5): arenas pick a style from the weighted lists by the seed, the
// other kinds take their fixed style; a style's material override replaces the theme's material.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Materials/Material.h"

namespace RunRoomStylesTest
{
	FLevelArenaStyleEntry Entry(const ULevelArenaStyle* Style, const float Weight = 1.f)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		Result.Weight = Weight;
		return Result;
	}

	/** Styles of one arena kind: two picked, one never (weight 0). */
	struct FKindStyles
	{
		ULevelArenaStyle* A = LevelParamsTest::MakeStyle<ULevelArenaStyle>();
		ULevelArenaStyle* B = LevelParamsTest::MakeStyle<ULevelArenaStyle>();
		ULevelArenaStyle* Never = LevelParamsTest::MakeStyle<ULevelArenaStyle>();
		TArray<FLevelArenaStyleEntry> Entries() const { return {Entry(A), Entry(B), Entry(Never, 0.f)}; }
		bool Has(const ULevelRoomStyle* Style) const { return Style == A || Style == B; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesPickTest, "TypicalShooter.Run.RoomStyles.Pick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunRoomStylesPickTest::RunTest(const FString& Parameters)
{
	using namespace RunRoomStylesTest;
	const FKindStyles Big, Small;
	FLevelBiomeRooms Rooms;
	Rooms.BigArenaStyles = Big.Entries();
	Rooms.SmallArenaStyles = Small.Entries();
	Rooms.BossArenaStyle = NewObject<ULevelBossArenaStyle>();
	Rooms.CorridorStyle = LevelParamsTest::MakeStyle<ULevelCorridorStyle>();
	Rooms.ElevatorStyle = NewObject<ULevelElevatorStyle>();
	Rooms.ShopStyle = LevelParamsTest::MakeStyle<ULevelShopStyle>();
	Rooms.RewardRoomStyle = NewObject<ULevelRoomStyle>();
	FLevelBiomeRooms ArenasOnly;
	ArenasOnly.BigArenaStyles = Rooms.BigArenaStyles;
	ArenasOnly.SmallArenaStyles = Rooms.SmallArenaStyles;

	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	TSet<const ULevelRoomStyle*> Seen;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 20, Layout))
		{
			continue;
		}
		const TArray<const ULevelRoomStyle*> Styles = LevelRoomStyles::Pick(Rooms, Layout);
		if (!TestEqual(TEXT("A style per block"), Styles.Num(), Layout.Blocks.Num()))
		{
			return false;
		}
		TestTrue(TEXT("The same pick every time"), Styles == LevelRoomStyles::Pick(Rooms, Layout));
		const TArray<const ULevelRoomStyle*> ArenaStyles = LevelRoomStyles::Pick(ArenasOnly, Layout);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const ULevelRoomStyle* Style = Styles[Block];
			Seen.Add(Style);
			switch (Layout.Blocks[Block].Kind)
			{
			case ELevelRoomKind::BossArena: TestTrue(TEXT("The boss arena style"), Style == Rooms.BossArenaStyle); break;
			case ELevelRoomKind::BigArena: TestTrue(TEXT("A big arena's style"), Big.Has(Style)); break;
			case ELevelRoomKind::SmallArena: TestTrue(TEXT("A small arena's style"), Small.Has(Style)); break;
			case ELevelRoomKind::Shop: TestTrue(TEXT("The shop style"), Style == Rooms.ShopStyle); break;
			case ELevelRoomKind::RewardRoom: TestTrue(TEXT("The reward room style"), Style == Rooms.RewardRoomStyle); break;
			case ELevelRoomKind::Entrance:
			case ELevelRoomKind::MainExit:
			case ELevelRoomKind::BonusElevator: TestTrue(TEXT("The elevator style"), Style == Rooms.ElevatorStyle); break;
			default: TestTrue(TEXT("Corridors (and normal rooms, until removed) take the corridor style"), Style == Rooms.CorridorStyle); break;
			}
			// Arenas pick as before, whatever the other kinds' styles.
			TestEqual(TEXT("An arena's pick does not depend on the other rooms"), ArenaStyles[Block], LevelRoomStyles::GetArenaEntries(Rooms, Layout.Blocks[Block].Kind) ? Style : nullptr);
		}
	}
	TestTrue(TEXT("Both weighted styles of a kind appear"), Seen.Contains(Big.A) && Seen.Contains(Big.B));
	TestFalse(TEXT("A zero weight style never"), Seen.Contains(Big.Never) || Seen.Contains(Small.Never));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesMaterialTest, "TypicalShooter.Run.RoomStyles.Material",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunRoomStylesMaterialTest::RunTest(const FString& Parameters)
{
	UMaterial* Master = NewObject<UMaterial>();
	UMaterial* Override = NewObject<UMaterial>();
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = Master;
	ULevelRoomStyle* Style = NewObject<ULevelRoomStyle>();
	FLevelMaterialOverride& Floor = Style->MaterialOverrides.AddDefaulted_GetRef();
	Floor.Role = ELevelTileRole::Floor;
	Floor.Material = Override;
	const auto Get = [Theme](const ULevelRoomStyle* Of, const ELevelTileRole Role) { return LevelRoomStyles::GetMaterial(Theme, Of, Role).Get(); };
	TestTrue(TEXT("The style's override replaces the theme's material"), Get(Style, ELevelTileRole::Floor) == Override);
	TestTrue(TEXT("Other structural roles: the theme's master material"), Get(Style, ELevelTileRole::Wall) == Master);
	TestTrue(TEXT("No style: the theme's"), Get(nullptr, ELevelTileRole::Floor) == Master);
	TestNull(TEXT("Decor keeps its own"), Get(Style, ELevelTileRole::Cover));
	TestNull(TEXT("Niches keep their own lit props"), Get(Style, ELevelTileRole::Cover));
	TestNull(TEXT("No theme, no override: the tile's own"), LevelRoomStyles::GetMaterial(nullptr, nullptr, ELevelTileRole::Wall).Get());
	return true;
}

#endif
