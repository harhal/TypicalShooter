// Tests for picking a tile of a set for a piece (LevelTiles R2): filtered tiles first, weights, determinism.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestMake.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTilesPickTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Adds a plain tile of a class of its own: the set's first, second... of them. */
	TSoftClassPtr<ALevelTileActor> AddTile(ULevelTileSet& Set, const ELevelTileRole Role, const float Weight = 1.f)
	{
		const FLevelTileSetRole* Group = Set.FindRole(Role);
		const TSoftClassPtr<ALevelTileActor> Class = LevelTileTest::GetPieces()[Group ? Group->Entries.Num() : 0];
		Set.AddTile(Role, Class, Weight);
		return Class;
	}

	FLevelTileQuery MakeQuery(const ELevelTileRole Role, const ELevelRoomKind RoomKind = ELevelRoomKind::Corridor, const int32 Layers = 1)
	{
		FLevelTileQuery Query;
		Query.Role = Role;
		Query.RoomKind = RoomKind;
		Query.Layers = Layers;
		return Query;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPickNoneTest, "TypicalShooter.LevelTiles.PickNone", LevelTilesPickTest::Flags)
bool FLevelTilesPickNoneTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPickTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	TestTrue(TEXT("empty set"), LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Wall), 1).IsNull());
	AddTile(*Set, ELevelTileRole::Floor);
	AddTile(*Set, ELevelTileRole::Wall, 0.f);
	Set->Roles.FindByPredicate([](const FLevelTileSetRole& Role) { return Role.Role == ELevelTileRole::Wall; })->Entries.AddDefaulted();
	TestTrue(TEXT("no tile of the role with a positive entry weight"), LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Wall), 1).IsNull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPickFilteredFirstTest, "TypicalShooter.LevelTiles.PickFilteredFirst", LevelTilesPickTest::Flags)
bool FLevelTilesPickFilteredFirstTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPickTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	const TSoftClassPtr<ALevelTileActor> General = AddTile(*Set, ELevelTileRole::Floor, 100.f);
	const TSoftClassPtr<ALevelTileActor> Arena = AddTile(*Set, ELevelTileRole::Floor);
	AddTile(*Set, ELevelTileRole::Floor);
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		TestTrue(TEXT("all floor candidates are available in all room kinds"),
			LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Floor, ELevelRoomKind::BigArena), Seed) == General
			|| LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Floor, ELevelRoomKind::BigArena), Seed) == Arena);
	}

	const TSoftClassPtr<ALevelTileActor> AnyChamfer = AddTile(*Set, ELevelTileRole::ChamferCorner);
	const TSoftClassPtr<ALevelTileActor> TallChamfer = AddTile(*Set, ELevelTileRole::ChamferCorner);
	TestTrue(TEXT("height no longer filters tile candidates"), LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::ChamferCorner, ELevelRoomKind::Corridor, 2), 3) == AnyChamfer
		|| LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::ChamferCorner, ELevelRoomKind::Corridor, 2), 3) == TallChamfer);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPickWeightedTest, "TypicalShooter.LevelTiles.PickWeighted", LevelTilesPickTest::Flags)
bool FLevelTilesPickWeightedTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPickTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	const TSoftClassPtr<ALevelTileActor> Common = AddTile(*Set, ELevelTileRole::Wall, 3.f);
	const TSoftClassPtr<ALevelTileActor> Rare = AddTile(*Set, ELevelTileRole::Wall, 1.f);
	int32 CommonCount = 0, RareCount = 0;
	for (int32 Seed = 0; Seed < 4000; ++Seed)
	{
		const TSoftClassPtr<ALevelTileActor> Picked = LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Wall), Seed);
		CommonCount += Picked == Common;
		RareCount += Picked == Rare;
	}
	TestEqual(TEXT("always one of the two"), CommonCount + RareCount, 4000);
	TestTrue(FString::Printf(TEXT("about 3 : 1 (%d : %d)"), CommonCount, RareCount), CommonCount > RareCount * 2.4 && CommonCount < RareCount * 3.7);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPickDeterministicTest, "TypicalShooter.LevelTiles.PickDeterministic", LevelTilesPickTest::Flags)
bool FLevelTilesPickDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPickTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AddTile(*Set, ELevelTileRole::Doorway);
	}
	bool bVaries = false;
	for (int32 Seed = 0; Seed < 50; ++Seed)
	{
		const TSoftClassPtr<ALevelTileActor> First = LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Doorway), Seed);
		TestTrue(TEXT("same seed, same tile"), LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Doorway), Seed) == First);
		bVaries |= First != LevelTiles::Pick(*Set, MakeQuery(ELevelTileRole::Doorway), 0);
	}
	TestTrue(TEXT("seeds pick different tiles"), bVaries);
	return true;
}

#endif
