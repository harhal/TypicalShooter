// Tests of the generated slums biome content (SlumsBiome): run after -run=ApplyLevelGenContent.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Algo/AllOf.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Run/RunDefinition.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/MaterialInstance.h"

namespace SlumsBiomeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* ThemePath = TEXT("/Game/LevelGen/Slums/DA_Theme_Slums.DA_Theme_Slums");
	const TCHAR* SetPath = TEXT("/Game/LevelGen/Slums/Tiles/DA_TileSet_Slums.DA_TileSet_Slums");
	const TCHAR* BiomePath = TEXT("/Game/LevelGen/Slums/DA_Biome_Slums.DA_Biome_Slums");
	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");
	const TCHAR* TexturedPath = TEXT("/Game/LevelGen/Slums/M_LevelTheme_Textured.M_LevelTheme_Textured");

	/** An instance of the textured theme material with a kit texture. */
	bool IsKitTextured(const UMaterialInterface* Material)
	{
		const UMaterialInstance* Instance = Cast<UMaterialInstance>(Material);
		UTexture* Texture = nullptr;
		return Instance && Instance->Parent && Instance->Parent->GetPathName() == TexturedPath
			&& Instance->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Kit.Diffuse")), Texture) && Texture
			&& Texture->GetPathName().StartsWith(TEXT("/Game/PA_UrbanCity/"));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsThemeValidTest, "TypicalShooter.LevelTiles.SlumsThemeValid", SlumsBiomeTest::Flags)
bool FSlumsThemeValidTest::RunTest(const FString& Parameters)
{
	using namespace SlumsBiomeTest;
	const ULevelTheme* Theme = LoadObject<ULevelTheme>(nullptr, ThemePath);
	if (!TestNotNull(TEXT("The slums theme exists"), Theme))
	{
		return false;
	}
	TestEqual(TEXT("No theme issues"), LevelTileValidation::CheckTheme(*Theme).Num(), 0);
	TestTrue(TEXT("A kit textured master material"), IsKitTextured(Theme->ThemeMaterial.LoadSynchronous()));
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
	for (const ULevelTile* Tile : Set->GetTiles())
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
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Elevator, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Cover, ELevelTileRole::Pillar, ELevelTileRole::Chamfer, ELevelTileRole::Door, ELevelTileRole::Lift,
		ELevelTileRole::ElevatorCab, ELevelTileRole::PuzzleTarget, ELevelTileRole::PuzzleDestructible, ELevelTileRole::PuzzleButton,
		ELevelTileRole::PuzzleLamps, ELevelTileRole::Mechanism, ELevelTileRole::ShopOffer, ELevelTileRole::Container})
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
	TestTrue(TEXT("The slums theme"), Biome->Theme && Biome->Theme->GetPathName() == ThemePath);
	const FLevelBiomeRooms& Rooms = Biome->Rooms;
	TArray<const ULevelRoomStyle*> Styles;
	Styles.Add(Rooms.CorridorStyle);
	Styles.Add(Rooms.ElevatorStyle);
	Styles.Add(Rooms.ShopStyle);
	Styles.Add(Rooms.RewardRoomStyle);
	for (const TArray<FLevelArenaStyleEntry>* List : {&Rooms.SmallArenaStyles, &Rooms.BigArenaStyles})
	{
		for (const FLevelArenaStyleEntry& Entry : *List)
		{
			Styles.Add(Entry.Style);
		}
	}
	for (const ULevelRoomStyle* Style : Styles)
	{
		if (!TestNotNull(TEXT("Every room kind has a style"), Style))
		{
			continue;
		}
		const FString What = Style->GetName();
		// Its own set (the cores of its rooms only; the elevator's adds the exit) over the slums tiles.
		const ULevelTileSet* SlumsSet = LoadObject<ULevelTileSet>(nullptr, SetPath);
		TestTrue(What + TEXT(": the slums tiles"), Style->TileSet && SlumsSet && !Style->TileSet->GetTiles().IsEmpty()
			&& Algo::AllOf(Style->TileSet->GetTiles(), [SlumsSet](const ULevelTile* Tile)
			{
				return Tile && (Tile->Role == ELevelTileRole::Exit || SlumsSet->GetTiles().Contains(Tile));
			}));
		for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Wall, ELevelTileRole::Elevator, ELevelTileRole::Cover})
		{
			TestTrue(FString::Printf(TEXT("%s: role %d kit textured"), *What, static_cast<int32>(Role)),
				IsKitTextured(LevelRoomStyles::GetMaterial(Biome->Theme, Style, Role).LoadSynchronous()));
		}
	}
	for (const FLevelTileIssue& Issue : LevelTileValidation::CheckBiome(*Biome))
	{
		AddError(TEXT("Biome check: ") + Issue.Message);
	}
	return true;
}

#endif
