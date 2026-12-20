// Content test for the run's biome folders (RunBiomes R3, R7): needs -run=ApplyBiomesContent first.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Run/BiomeContent.h"

namespace RunBiomeBiomesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace RunBiomeCatalogue;

	bool IsStyle(const UObject* Asset, const FStyle* Expected)
	{
		return Expected ? Asset && Asset->GetPackage()->GetName() == BiomeContent::GetStylePath(*Expected) : Asset == nullptr;
	}

	void CheckArenas(FAutomationTestBase& Test, const FString& What, const TArray<FLevelArenaStyleEntry>& Actual,
		const TArray<TPair<const FStyle*, float>>& Expected)
	{
		if (!Test.TestEqual(What + TEXT(" count"), Actual.Num(), Expected.Num()))
		{
			return;
		}
		for (int32 Index = 0; Index < Expected.Num(); ++Index)
		{
			Test.TestTrue(What + TEXT(" style"), IsStyle(Actual[Index].Style, Expected[Index].Key));
			Test.TestEqual(What + TEXT(" weight"), Actual[Index].Weight, Expected[Index].Value);
		}
	}

	void CheckNoErrors(FAutomationTestBase& Test, const FString& What, const TArray<FLevelTileIssue>& Issues)
	{
		for (const FLevelTileIssue& Issue : Issues)
		{
			Test.TestTrue(What + TEXT(": ") + Issue.Message, Issue.Severity != ELevelTileIssueSeverity::Error);
		}
	}

	void CheckTheme(FAutomationTestBase& Test, const FBiome& Biome, const ULevelTheme* Theme)
	{
		const FString Folder = BiomeContent::GetBiomeFolder(Biome);
		if (!Test.TestTrue(Biome.Name + TEXT(": theme in its folder"), Theme && Theme->GetPackage()->GetName() == Folder / (TEXT("DA_Theme_") + Biome.Name)))
		{
			return;
		}
		Test.TestEqual(Biome.Name + TEXT(": base colour"), Theme->Colors.BaseColor, Biome.BaseColor);
		Test.TestEqual(Biome.Name + TEXT(": accent colour"), Theme->Colors.AccentColor, Biome.AccentColor);
		Test.TestEqual(Biome.Name + TEXT(": light tint"), Theme->LightTint, Biome.LightTint);
		const UMaterialInstanceConstant* Surface = Cast<UMaterialInstanceConstant>(Theme->ThemeMaterial.LoadSynchronous());
		Test.TestTrue(Biome.Name + TEXT(": surface material"), Surface
			&& Surface->GetPackage()->GetName() == Folder / TEXT("Materials") / (TEXT("MI_") + Biome.Name + TEXT("_Surface"))
			&& Surface->Parent && Surface->Parent->GetName() == TEXT("M_LevelTheme"));
		CheckNoErrors(Test, Biome.Name + TEXT(" theme"), LevelTileValidation::CheckTheme(*Theme));
	}

	void CheckRooms(FAutomationTestBase& Test, const FBiome& Biome, const FLevelBiomeRooms& Rooms)
	{
		const FBiomeStyles Expected = GetBiomeStyles(Biome);
		Test.TestTrue(Biome.Name + TEXT(": corridor"), IsStyle(Rooms.CorridorStyle, Expected.Corridor));
		Test.TestTrue(Biome.Name + TEXT(": elevator"), IsStyle(Rooms.ElevatorStyle, Expected.Elevator));
		Test.TestTrue(Biome.Name + TEXT(": shop"), IsStyle(Rooms.ShopStyle, Expected.Shop));
		Test.TestTrue(Biome.Name + TEXT(": reward room"), IsStyle(Rooms.RewardRoomStyle, Expected.RewardRoom));
		CheckArenas(Test, Biome.Name + TEXT(": big arena"), Rooms.BigArenaStyles, Expected.BigArenas);
		CheckArenas(Test, Biome.Name + TEXT(": small arena"), Rooms.SmallArenaStyles, Expected.SmallArenas);
		TArray<const ULevelRoomStyle*> Styles = {Rooms.CorridorStyle, Rooms.ElevatorStyle, Rooms.ShopStyle, Rooms.RewardRoomStyle};
		for (const FLevelArenaStyleEntry& Entry : Rooms.BigArenaStyles)
		{
			Styles.Add(Entry.Style);
		}
		for (const FLevelArenaStyleEntry& Entry : Rooms.SmallArenaStyles)
		{
			Styles.Add(Entry.Style);
		}
		for (const ULevelRoomStyle* Style : Styles)
		{
			if (Style)
			{
				CheckNoErrors(Test, Style->GetName(), LevelTileValidation::CheckStyle(*Style));
			}
		}
	}

	void CheckBiome(FAutomationTestBase& Test, const FBiome& Biome)
	{
		const FString Path = BiomeContent::GetBiomePath(Biome);
		const ULevelBiome* Asset = LoadObject<ULevelBiome>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
		if (!Test.TestNotNull(Biome.Name + TEXT(": biome asset ") + Path, Asset))
		{
			return;
		}
		Test.TestEqual(Biome.Name + TEXT(": display name"), Asset->DisplayName.ToString(), Biome.DisplayName);
		Test.TestNotNull(Biome.Name + TEXT(": icon"), Asset->Icon.Get());
		Test.TestNotNull(Biome.Name + TEXT(": loot table"), Asset->LootTable.Get());
		CheckTheme(Test, Biome, Asset->Theme);
		CheckRooms(Test, Biome, Asset->Rooms);
		CheckNoErrors(Test, Biome.Name, LevelTileValidation::CheckBiome(*Asset));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeBiomesValidTest, "TypicalShooter.RunBiomes.BiomesValid", RunBiomeBiomesTest::Flags)
bool FRunBiomeBiomesValidTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeBiomesTest;
	for (const FBiome& Biome : GetBiomes())
	{
		CheckBiome(*this, Biome);
	}
	CheckBiome(*this, GetFinale());
	return true;
}

#endif
