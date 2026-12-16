// A biome's shop and reward room cores need reward points (LevelGenerationRules B4a, BiomeSettings: the style's set holds
// its cores, so the check runs across the biome).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesBiomeRewardCoresTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelCoreTile* MakeCore(UClass* Prefab)
	{
		ULevelCoreTile* Core = NewObject<ULevelCoreTile>();
		Core->Prefab = Prefab;
		return Core;
	}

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
	TestEqual(TEXT("No cores: fine"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 0);

	ULevelTileSet* ShopSet = LevelBiomeTest::MakeSet();
	ShopSet->AddTile(MakeCore(ALevelGreyCoreCounter::StaticClass()));
	LevelBiomeTest::GetShopStyle(*Biome).TileSet = ShopSet;
	TestEqual(TEXT("The counter has its reward points"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 0);

	ULevelTileSet* VaultSet = LevelBiomeTest::MakeSet();
	VaultSet->AddTile(MakeCore(AActor::StaticClass()));
	const_cast<ULevelRoomStyle*>(Biome->Rooms.RewardRoomStyle.Get())->TileSet = VaultSet;
	TestEqual(TEXT("A reward room core without a reward point is an error"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 1);

	ULevelTileSet* ArenaSet = LevelBiomeTest::MakeSet();
	ArenaSet->AddTile(MakeCore(AActor::StaticClass()));
	LevelBiomeTest::GetArenaStyle(*Biome).TileSet = ArenaSet;
	TestEqual(TEXT("Arena cores need none"), CountErrors(LevelTileValidation::CheckBiome(*Biome)), 1);
	return true;
}

#endif
