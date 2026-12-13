// Tests of the generated slums biome content (SlumsBiome): run after -run=ApplyLevelGenContent.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "Run/RunDefinition.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/MaterialInstance.h"

namespace SlumsBiomeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* StylePath = TEXT("/Game/LevelGen/Slums/DA_TileStyle_Slums.DA_TileStyle_Slums");
	const TCHAR* SetPath = TEXT("/Game/LevelGen/Slums/Tiles/DA_TileSet_Slums.DA_TileSet_Slums");
	const TCHAR* BiomePath = TEXT("/Game/LevelGen/Slums/DA_Biome_Slums.DA_Biome_Slums");
	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");
	const TCHAR* TexturedPath = TEXT("/Game/LevelGen/Slums/M_LevelTheme_Textured.M_LevelTheme_Textured");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsStyleValidTest, "TypicalShooter.LevelTiles.SlumsStyleValid", SlumsBiomeTest::Flags)
bool FSlumsStyleValidTest::RunTest(const FString& Parameters)
{
	using namespace SlumsBiomeTest;
	const ULevelTileStyle* Style = LoadObject<ULevelTileStyle>(nullptr, StylePath);
	if (!TestNotNull(TEXT("The slums style exists"), Style))
	{
		return false;
	}
	TestEqual(TEXT("No style issues"), LevelTileValidation::CheckStyle(*Style).Num(), 0);
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Wall, ELevelTileRole::Ramp, ELevelTileRole::Stripe})
	{
		const UMaterialInstance* Instance = Cast<UMaterialInstance>(Style->Theme.GetMaterial(Role).LoadSynchronous());
		UTexture* Texture = nullptr;
		TestTrue(FString::Printf(TEXT("Role %d: a textured theme material with a kit texture"), static_cast<int32>(Role)),
			Instance && Instance->Parent && Instance->Parent->GetPathName() == TexturedPath
			&& Instance->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Kit.Diffuse")), Texture) && Texture
			&& Texture->GetPathName().StartsWith(TEXT("/Game/PA_UrbanCity/")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsSetValidTest, "TypicalShooter.LevelTiles.SlumsSetValid", SlumsBiomeTest::Flags)
bool FSlumsSetValidTest::RunTest(const FString& Parameters)
{
	using namespace SlumsBiomeTest;
	const ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, SetPath);
	if (!TestNotNull(TEXT("The slums set exists"), Set))
	{
		return false;
	}
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry;
	TSet<ELevelTileRole> Roles;
	for (const ULevelTile* Tile : Set->Tiles)
	{
		if (!TestNotNull(TEXT("No empty entries"), Tile))
		{
			continue;
		}
		Roles.Add(Tile->Role);
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, *Tile, Geometry))
		{
			if (Issue.Severity == ELevelTileIssueSeverity::Error)
			{
				AddError(FString::Printf(TEXT("%s: %s"), *Tile->GetName(), *Issue.Message));
			}
		}
	}
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Ramp, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Stripe, ELevelTileRole::DoorStripe, ELevelTileRole::Chamfer})
	{
		TestTrue(FString::Printf(TEXT("A tile of role %d"), static_cast<int32>(Role)), Roles.Contains(Role));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsFirstLevelTest, "TypicalShooter.Run.SlumsFirstLevel", SlumsBiomeTest::Flags)
bool FSlumsFirstLevelTest::RunTest(const FString& Parameters)
{
	using namespace SlumsBiomeTest;
	const ULevelBiome* Biome = LoadObject<ULevelBiome>(nullptr, BiomePath);
	const URunDefinition* Run = LoadObject<URunDefinition>(nullptr, RunPath);
	if (!TestNotNull(TEXT("The slums biome"), Biome) || !TestNotNull(TEXT("The run"), Run) || !TestTrue(TEXT("Run levels"), Run->Levels.Num() > 1))
	{
		return false;
	}
	TestTrue(TEXT("The first level is in the slums only"), Run->Levels[0].Biomes.Num() == 1 && Run->Levels[0].Biomes[0].Biome == Biome);
	TestTrue(TEXT("The slums tiles"), Biome->Rooms.TileSet && Biome->Rooms.TileSet->GetPathName() == SetPath);
	TestTrue(TEXT("The slums style"), Biome->Style && Biome->Style->GetPathName() == StylePath);
	TestTrue(TEXT("Room styles overridden"), !Biome->Rooms.StyleOverrides.IsEmpty());
	for (const FLevelRoomStyleOverride& Override : Biome->Rooms.StyleOverrides)
	{
		const UMaterialInstance* Floor = Cast<UMaterialInstance>(Override.Theme.GetMaterial(ELevelTileRole::Floor).LoadSynchronous());
		TestTrue(FString::Printf(TEXT("%s: slums tiles and a textured floor"), *GetNameSafe(Override.Style)), Override.TileSet == Biome->Rooms.TileSet
			&& Floor && Floor->Parent && Floor->Parent->GetPathName() == TexturedPath);
	}
	return true;
}

#endif
