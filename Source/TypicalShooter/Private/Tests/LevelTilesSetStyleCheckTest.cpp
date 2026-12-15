// Tests for checks of tile sets and level themes (LevelTiles R6, BiomeSettings R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/Material.h"
#include "Misc/DataValidation.h"

namespace LevelTilesSetStyleCheckTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* AddTile(ULevelTileSet& Set, const ELevelTileRole Role, const TArray<ELevelRoomKind>& RoomKinds = {})
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = AActor::StaticClass();
		(void)RoomKinds;
		Set.AddTile(Tile);
		return Tile;
	}

	bool HasWarning(const TArray<FLevelTileIssue>& Issues, const TCHAR* Text)
	{
		return Issues.ContainsByPredicate([Text](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Warning && Issue.Message.Contains(Text);
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCheckSetTest, "TypicalShooter.LevelTiles.CheckSet", LevelTilesSetStyleCheckTest::Flags)
bool FLevelTilesCheckSetTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSetStyleCheckTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	AddTile(*Set, ELevelTileRole::Floor);
	AddTile(*Set, ELevelTileRole::Wall);
	Set->Roles.FindByPredicate([](const FLevelTileSetRole& Role) { return Role.Role == ELevelTileRole::Wall; })->Entries.AddDefaulted();
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckSet(*Set);
	for (const FLevelTileIssue& Issue : Issues)
	{
		AddInfo(Issue.Message);
	}
	TestFalse(TEXT("Wall candidate applies to every room kind"), HasWarning(Issues, TEXT("Wall")));
	TestTrue(TEXT("... and Elevator"), HasWarning(Issues, TEXT("Elevator")));
	TestFalse(TEXT("Floor has one"), HasWarning(Issues, TEXT("Floor")));
	TestFalse(TEXT("Optional roles are not asked for"), HasWarning(Issues, TEXT("Niche")) || HasWarning(Issues, TEXT("Railing")));
	TestTrue(TEXT("Empty entries"), HasWarning(Issues, TEXT("empty")));
	TestTrue(TEXT("No spawn point tile: arenas without a core have no spawn points"), HasWarning(Issues, TEXT("Spawn Point")));
	AddTile(*Set, ELevelTileRole::SpawnPoint);
	TestFalse(TEXT("With one, no such warning"), HasWarning(LevelTileValidation::CheckSet(*Set), TEXT("Spawn Point")));
	TestFalse(TEXT("No errors"), Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));

	FDataValidationContext Context;
	TestEqual(TEXT("Warnings keep the set valid"), Set->IsDataValid(Context), EDataValidationResult::Valid);
	TestTrue(TEXT("... but are reported"), Context.GetNumWarnings() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCheckThemeTest, "TypicalShooter.LevelTiles.CheckTheme", LevelTilesSetStyleCheckTest::Flags)
bool FLevelTilesCheckThemeTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSetStyleCheckTest;
	UMaterialInterface* Themed = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LevelGen/Run/MI_LevelTheme_Accent.MI_LevelTheme_Accent"));
	if (!TestNotNull(TEXT("Theme material"), Themed))
	{
		return false;
	}
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = NewObject<UMaterial>();
	TestEqual(TEXT("No colours: any material"), LevelTileValidation::CheckTheme(*Theme).Num(), 0);
	Theme->Colors.bBaseColor = true;
	TestTrue(TEXT("A colour the master material cannot take"), HasWarning(LevelTileValidation::CheckTheme(*Theme), TEXT("Theme.Base")));
	Theme->ThemeMaterial = Themed;
	TestEqual(TEXT("The theme material takes the colours"), LevelTileValidation::CheckTheme(*Theme).Num(), 0);

	FDataValidationContext Context;
	TestEqual(TEXT("A fine theme is valid"), Theme->IsDataValid(Context), EDataValidationResult::Valid);
	return true;
}

#endif
