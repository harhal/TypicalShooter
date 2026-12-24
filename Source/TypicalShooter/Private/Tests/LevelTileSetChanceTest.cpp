// A tile set shows the chance of each entry (BiomeSettings T1): weight over the role's total of usable entries (a tile and
// a weight above 0), the same odds LevelTiles::Pick rolls with.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestPieces.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileSetChanceTest, "TypicalShooter.LevelTiles.SetChance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileSetChanceTest::RunTest(const FString& Parameters)
{
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(ELevelTileRole::Floor, ALevelTileTestPiece::StaticClass(), 3.f);
	Set->AddTile(ELevelTileRole::Floor, ALevelTileTestPieceB::StaticClass(), 1.f);
	Set->AddTile(ELevelTileRole::Floor, ALevelTileTestPieceC::StaticClass(), 0.f);
	FLevelTileSetRole& Role = Set->Roles[0];
	Role.Entries.Add({nullptr, 5.f});

	TestEqual(TEXT("Weight 3 of 4"), Role.GetChance(0), 0.75f);
	TestEqual(TEXT("Weight 1 of 4"), Role.GetChance(1), 0.25f);
	TestEqual(TEXT("Weight 0: never"), Role.GetChance(2), 0.f);
	TestEqual(TEXT("No tile: never, not counted"), Role.GetChance(3), 0.f);
	TestEqual(TEXT("Out of range"), Role.GetChance(7), 0.f);

	int32 OftenPicks = 0;
	constexpr int32 Rolls = 4000;
	for (int32 Seed = 0; Seed < Rolls; ++Seed)
	{
		OftenPicks += LevelTiles::Pick(*Set, {Role.Role}, Seed) == ALevelTileTestPiece::StaticClass() ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("Pick rolls the shown odds (%d of %d)"), OftenPicks, Rolls),
		FMath::IsNearlyEqual(static_cast<float>(OftenPicks) / Rolls, Role.GetChance(0), 0.03f));
	return true;
}

#endif
