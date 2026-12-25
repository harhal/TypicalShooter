// Tests for checks of tile sets and level themes (LevelTiles R6, BiomeSettings R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "TileTestContent.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/Material.h"
#include "Misc/DataValidation.h"

namespace LevelTilesSetStyleCheckTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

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
	Set->AddTile(ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	Set->AddTile(ELevelTileRole::Wall, TileTestContent::GetPrefab(ELevelTileRole::Wall));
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
	TestFalse(TEXT("Cover is the arena styles' need too"), HasWarning(Issues, TEXT("Cover")));
	TestTrue(TEXT("Empty entries"), HasWarning(Issues, TEXT("empty")));
	TestFalse(TEXT("A spawn point tile is the arena styles' need (StyleRoles), not every set's"), HasWarning(Issues, TEXT("Spawn Point")));
	TestFalse(TEXT("No errors"), Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));

	FDataValidationContext Context;
	TestEqual(TEXT("Warnings keep the set valid"), Set->IsDataValid(Context), EDataValidationResult::Valid);
	TestTrue(TEXT("... but are reported"), Context.GetNumWarnings() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesSetRoleMismatchTest, "TypicalShooter.LevelTiles.SetRoleMismatch", LevelTilesSetStyleCheckTest::Flags)

bool FLevelTilesSetRoleMismatchTest::RunTest(const FString& Parameters)
{
	const auto CountMismatches = [](const ULevelTileSet& Set)
	{
		return LevelTileValidation::CheckSet(Set).FilterByPredicate([](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("does not belong"));
		}).Num();
	};
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	TestEqual(TEXT("A floor among the floors"), CountMismatches(*Set), 0);
	Set->AddTile(ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Wall));
	TestEqual(TEXT("A wall among the floors is an error"), CountMismatches(*Set), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCheckThemeTest, "TypicalShooter.LevelTiles.CheckTheme", LevelTilesSetStyleCheckTest::Flags)
bool FLevelTilesCheckThemeTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSetStyleCheckTest;
	UMaterialInterface* Themed = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Accent.MI_LevelTheme_Accent"));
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
