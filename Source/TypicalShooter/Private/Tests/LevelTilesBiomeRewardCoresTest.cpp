// A biome's reward room cores need reward points (LevelGenerationRules B4a, BiomeSettings: the style's set holds
// its cores, so the check runs across the biome).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesBiomeRewardCoresTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	int32 CountErrors(const TArray<FLevelTileIssue>& Issues)
	{
		return Issues.FilterByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBiomeRewardCoresTest, "TypicalShooter.LevelTiles.BiomeRewardCores", LevelTilesBiomeRewardCoresTest::Flags)
bool FLevelTilesBiomeRewardCoresTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesBiomeRewardCoresTest;
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	LevelBiomeTest::SetBoss(*Biome, AEnemyCharacter::StaticClass());
	TestEqual(TEXT("No cores: fine"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 0);

	ULevelTileSet* ShopSet = LevelBiomeTest::MakeSet();
	ShopSet->AddTile(ELevelTileRole::Shop, ALevelTileTestShop::StaticClass());
	LevelBiomeTest::GetShopStyle(*Biome).TileSet = ShopSet;
	TestEqual(TEXT("A shop tile needs none"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 0);

	ULevelTileSet* VaultSet = LevelBiomeTest::MakeSet();
	VaultSet->AddTile(ELevelTileRole::Core, ALevelTileTestHallCore::StaticClass());
	const_cast<ULevelRoomStyle*>(Biome->Rooms.RewardRoomStyle.Get())->TileSet = VaultSet;
	TestEqual(TEXT("A reward room core without a reward point is an error"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 1);

	ULevelTileSet* ArenaSet = LevelBiomeTest::MakeSet();
	ArenaSet->AddTile(ELevelTileRole::Core, ALevelTileTestHallCore::StaticClass());
	LevelBiomeTest::GetArenaStyle(*Biome).TileSet = ArenaSet;
	TestEqual(TEXT("Arena cores need none"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 1);
	return true;
}

#endif
