// Content test of the run's biomes (RunBiomes R3, R7, R10; edited by hand): every biome of DA_Run_Default has a name, an
// icon, a loot table and a valid theme in its scope, the room styles its levels need, and passes validation.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/LevelRewardContainers.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/DataValidation.h"
#include "Tests/RunContentTestFixture.h"

namespace RunBiomeBiomesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	void CheckNoErrors(FAutomationTestBase& Test, const FString& What, const TArray<FLevelTileIssue>& Issues)
	{
		for (const FLevelTileIssue& Issue : Issues)
		{
			Test.TestTrue(What + TEXT(": ") + Issue.Message, Issue.Severity != ELevelTileIssueSeverity::Error);
		}
	}

	void CheckTheme(FAutomationTestBase& Test, const ULevelBiome& Biome, const ULevelTheme* Theme)
	{
		const FString What = Biome.GetName();
		if (!Test.TestTrue(What + TEXT(": theme in the biome's scope"), Theme && RunContentTest::GetScope(Theme) == RunContentTest::GetScope(&Biome)))
		{
			return;
		}
		const UMaterialInstanceConstant* Surface = Cast<UMaterialInstanceConstant>(Theme->ThemeMaterial.LoadSynchronous());
		Test.TestTrue(What + TEXT(": surface material over M_LevelTheme"), Surface && Surface->Parent && Surface->Parent->GetName() == TEXT("M_LevelTheme"));
		CheckNoErrors(Test, What + TEXT(" theme"), LevelTileValidation::CheckTheme(*Theme));
	}

	/** A level biome needs every kind of room. */
	void CheckRooms(FAutomationTestBase& Test, const ULevelBiome& Biome)
	{
		const FString What = Biome.GetName();
		const FLevelBiomeRooms& Rooms = Biome.Rooms;
		Test.TestNotNull(What + TEXT(": elevator"), Rooms.ElevatorStyle.Get());
		Test.TestNotNull(What + TEXT(": boss arena"), Rooms.BossArenaStyle.Get());
		Test.TestTrue(What + TEXT(": a big arena"), Rooms.BigArenaStyles.ContainsByPredicate([](const FLevelArenaStyleEntry& Entry) { return Entry.Style && Entry.Weight > 0.f; }));
		Test.TestNotNull(What + TEXT(": corridor"), Rooms.CorridorStyle.Get());
		Test.TestNotNull(What + TEXT(": shop"), Rooms.ShopStyle.Get());
		Test.TestNotNull(What + TEXT(": reward room"), Rooms.RewardRoomStyle.Get());
		Test.TestTrue(What + TEXT(": a small arena"), Rooms.SmallArenaStyles.ContainsByPredicate([](const FLevelArenaStyleEntry& Entry) { return Entry.Style && Entry.Weight > 0.f; }));
		for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(Biome))
		{
			CheckNoErrors(Test, Style->GetName(), LevelTileValidation::CheckStyle(*Style));
		}
	}

	void CheckBiome(FAutomationTestBase& Test, const ULevelBiome& Biome)
	{
		const FString What = Biome.GetName();
		Test.TestTrue(What + TEXT(": in /Game/Levels/Biomes"), RunContentTest::GetPackage(&Biome).StartsWith(TEXT("/Game/Levels/Biomes/")));
		Test.TestFalse(What + TEXT(": display name"), Biome.DisplayName.IsEmpty());
		Test.TestNotNull(What + TEXT(": icon"), Biome.Icon.Get());
		Test.TestNotNull(What + TEXT(": shop loot table"), Biome.ShopLootTable.Get());
		if (Test.TestNotNull(What + TEXT(": reward containers"), Biome.RewardContainers.Get()))
		{
			FDataValidationContext Context;
			Biome.RewardContainers->IsDataValid(Context);
			Test.TestEqual(What + TEXT(": every place has containers with loot"), Context.GetNumErrors(), 0u);
		}
		CheckTheme(Test, Biome, Biome.Theme);
		CheckRooms(Test, Biome);
		CheckNoErrors(Test, What, LevelTileValidation::CheckBiome(Biome));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeBiomesValidTest, "TypicalShooter.RunBiomes.BiomesValid", RunBiomeBiomesTest::Flags)
bool FRunBiomeBiomesValidTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeBiomesTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	const TArray<const ULevelBiome*> Biomes = RunContentTest::GetBiomes(*Run);
	TestFalse(TEXT("Level biomes"), Biomes.IsEmpty());
	for (const ULevelBiome* Biome : Biomes)
	{
		CheckBiome(*this, *Biome);
	}
	return true;
}

#endif
