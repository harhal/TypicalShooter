// Tests for the Content folder layout (ContentLayout R1-R3): type by name prefix, scope folders, tier names.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Content/ContentLayout.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentLayoutTypesTest, "TypicalShooter.ContentLayout.Types",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FContentLayoutTypesTest::RunTest(const FString& Parameters)
{
	using namespace ContentLayout;
	TestEqual(TEXT("arena style"), GetLevelsType(TEXT("DA_ArenaStyle_Market")), FString(TEXT("Styles")));
	TestEqual(TEXT("reward room style"), GetLevelsType(TEXT("DA_RewardRoomStyle_Vault")), FString(TEXT("Styles")));
	TestEqual(TEXT("tile set (not a tile)"), GetLevelsType(TEXT("DA_TileSet_ArenaStyle_Ritual")), FString(TEXT("TileSets")));
	TestEqual(TEXT("tile"), GetLevelsType(TEXT("DA_Tile_Slums_Wall")), FString(TEXT("Tiles")));
	TestEqual(TEXT("core"), GetLevelsType(TEXT("DA_Core_Safe")), FString(TEXT("Tiles")));
	TestEqual(TEXT("structure"), GetLevelsType(TEXT("DA_Structure_LaserProps")), FString(TEXT("Tiles")));
	TestEqual(TEXT("slot object"), GetLevelsType(TEXT("DA_Slot_Button")), FString(TEXT("SlotObjects")));
	TestEqual(TEXT("prefab"), GetLevelsType(TEXT("BP_GreyRoom_Wall")), FString(TEXT("Prefabs")));
	TestEqual(TEXT("encounter"), GetLevelsType(TEXT("DA_Encounter_Ritual")), FString(TEXT("Encounters")));
	TestEqual(TEXT("biome"), GetLevelsType(TEXT("DA_Biome_Slums")), FString(TEXT("Biomes")));
	TestEqual(TEXT("theme"), GetLevelsType(TEXT("DA_Theme_Slums")), FString(TEXT("Biomes")));
	TestEqual(TEXT("run"), GetLevelsType(TEXT("DA_Run_Default")), FString(TEXT("Runs")));
	TestEqual(TEXT("layout"), GetLevelsType(TEXT("DA_Layout_Finale")), FString(TEXT("Runs")));
	TestEqual(TEXT("material"), GetLevelsType(TEXT("M_LevelTheme")), FString(TEXT("Materials")));
	TestEqual(TEXT("material instance"), GetLevelsType(TEXT("MI_Slums_Surface")), FString(TEXT("Materials")));
	TestEqual(TEXT("map"), GetLevelsType(TEXT("Lvl_Rooms")), FString(TEXT("Maps")));
	TestEqual(TEXT("unknown"), GetLevelsType(TEXT("T_Something")), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentLayoutPathsTest, "TypicalShooter.ContentLayout.Paths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FContentLayoutPathsTest::RunTest(const FString& Parameters)
{
	using namespace ContentLayout;
	TestEqual(TEXT("tier"), GetTierFolder(2), FString(TEXT("Tier2")));
	TestEqual(TEXT("finale tier"), GetTierFolder(4), FString(TEXT("Finale")));
	TestEqual(TEXT("shared asset"), GetLevelsPath(FScope(), TEXT("DA_TileSet_GreyRooms")),
		FString(TEXT("/Game/Levels/TileSets/Common/Common/Common/DA_TileSet_GreyRooms")));
	const FScope Corridor{TEXT("Tier1"), TEXT("Slums"), TEXT("Corridor_Slums")};
	TestEqual(TEXT("a room's asset"), GetLevelsPath(Corridor, TEXT("BP_Slums_Wall")),
		FString(TEXT("/Game/Levels/Prefabs/Tier1/Slums/Corridor_Slums/BP_Slums_Wall")));
	TestEqual(TEXT("folder"), GetFolder(Enemies, TEXT("Blueprints"), FScope()), FString(TEXT("/Game/Enemies/Blueprints/Common/Common/Common")));
	TestEqual(TEXT("grey style"), GetGreyPath(TEXT("DA_ArenaStyle_Ritual")), FString(TEXT("/Game/Levels/Styles/Common/Common/Arena_Ritual/DA_ArenaStyle_Ritual")));
	TestEqual(TEXT("grey style set"), GetGreyPath(TEXT("DA_TileSet_ArenaStyle_Ritual")),
		FString(TEXT("/Game/Levels/TileSets/Common/Common/Arena_Ritual/DA_TileSet_ArenaStyle_Ritual")));
	TestEqual(TEXT("grey lift set"), GetGreyPath(TEXT("DA_TileSet_Elevator_Grey")),
		FString(TEXT("/Game/Levels/TileSets/Common/Common/Elevator_Grey/DA_TileSet_Elevator_Grey")));
	TestEqual(TEXT("grey reward room"), GetGreyPath(TEXT("DA_RewardRoomStyle_Vault")),
		FString(TEXT("/Game/Levels/Styles/Common/Common/RewardRoom_Vault/DA_RewardRoomStyle_Vault")));
	TestEqual(TEXT("shared grey set"), GetGreyPath(TEXT("DA_TileSet_GreyRooms")), FString(TEXT("/Game/Levels/TileSets/Common/Common/Common/DA_TileSet_GreyRooms")));
	TestEqual(TEXT("test biome"), GetGreyPath(TEXT("DA_Biome_Test")), FString(TEXT("/Game/Levels/Biomes/Common/Test/Common/DA_Biome_Test")));
	TestEqual(TEXT("grey prefab"), GetGreyPath(TEXT("BP_GreyRoom_Wall")), FString(TEXT("/Game/Levels/Prefabs/Common/Common/Common/BP_GreyRoom_Wall")));
	TestEqual(TEXT("object path"), ToObjectPath(TEXT("/Game/A/B")), FString(TEXT("/Game/A/B.B")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentLayoutSharedPathsTest, "TypicalShooter.ContentLayout.SharedPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FContentLayoutSharedPathsTest::RunTest(const FString& Parameters)
{
	using namespace ContentLayout;
	TestEqual(TEXT("loot template"), GetSharedPath(Items, TEXT("LootTemplates"), TEXT("DA_Loot_PainConverter")),
		FString(TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_PainConverter")));
	TestEqual(TEXT("item icons"), GetSharedFolder(Items, TEXT("Icons")), FString(TEXT("/Game/Items/Icons/Common/Common/Common")));
	TestEqual(TEXT("input actions"), GetSharedFolder(Input, TEXT("Actions")), FString(TEXT("/Game/Input/Actions/Common/Common/Common")));
	TestEqual(TEXT("ui font"), GetSharedPath(UserInterface, TEXT("Fonts"), TEXT("F_VT323")), FString(TEXT("/Game/UI/Fonts/Common/Common/Common/F_VT323")));
	TestEqual(TEXT("prototyping"), GetSharedFolder(Prototyping, TEXT("Materials")), FString(TEXT("/Game/Prototyping/Materials/Common/Common/Common")));
	TestEqual(TEXT("enemy meshes"), GetSharedFolder(Enemies, TEXT("Meshes")), FString(TEXT("/Game/Enemies/Meshes/Common/Common/Common")));
	return true;
}

#endif
