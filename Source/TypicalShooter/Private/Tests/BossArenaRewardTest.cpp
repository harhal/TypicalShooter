// Tests for what the beaten boss leaves (BossArena R7): the special reward at the arena's reward point and the key card beside
// it; the reward's rarity counts the way to the arena and the boss.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BossArenaTestFixture.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/Rooms/LevelRewardRarity.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelRoomsTestFixture.h"

namespace BossArenaRewardTest
{
	int32 FindBossReward(const FLevelRoomLayout& Layout)
	{
		return Layout.Rewards.IndexOfByPredicate([](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Boss; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaRewardPlanTest, "TypicalShooter.BossArena.Reward.Plan", RunBuildTest::Flags)
bool FBossArenaRewardPlanTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.Power.BranchShare = 1.f;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		const FString What = FString::Printf(TEXT("Seed %d: "), Seed);
		if (!TestTrue(What + TEXT("a level"), LevelRooms::Generate(Params, Seed, LevelRoomsTest::SeedCount, Layout)))
		{
			return false;
		}
		TestEqual(What + TEXT("one boss reward"), Layout.Rewards.FilterByPredicate([](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Boss; }).Num(), 1);
		const int32 Index = BossArenaRewardTest::FindBossReward(Layout);
		if (Index == INDEX_NONE)
		{
			return false;
		}
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		TestTrue(What + TEXT("in the boss arena"), Reward.Block == Layout.BossArena && Layout.GetBlockAt(Reward.Cell) == Layout.BossArena);
		TestFalse(What + TEXT("no puzzle for it"), Layout.Puzzles.ContainsByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Index; }));
		const TMap<int32, int32> Efforts = LevelRewardRarity::FindEasiestEfforts(Layout, Params);
		TestEqual(What + TEXT("a big arena's rarity + the way + the boss"), LevelRewardRarity::GetQuality(Layout, Params, Index, Efforts),
			Params.BigArenaQuality + Efforts.FindRef(Layout.BossArena) + Params.PuzzleEfforts.Boss);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaRewardGivenTest, "TypicalShooter.BossArena.Reward.Given", RunBuildTest::Flags)
bool FBossArenaRewardGivenTest::RunTest(const FString& Parameters)
{
	BossArenaTest::FBossLevel Level;
	const int32 Index = BossArenaRewardTest::FindBossReward(Level.Builder->GetLayout());
	const ULevelRewardPointComponent* Point = Index != INDEX_NONE ? Level.Builder->GetRewardPoint(Index) : nullptr;
	const ALevelKeyCard* Card = Level.Builder->GetKeyCard();
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena) || !TestNotNull(TEXT("Its reward point"), Point) || !TestNotNull(TEXT("The level's key card"), Card))
	{
		return false;
	}
	TestTrue(TEXT("Nothing before the fight"), !Point->GetContainer() && Card->GetCardState() == ELevelKeyCardState::Absent);

	Level.BeatBoss();
	const AItemsContainer* Container = Point->GetContainer();
	if (!TestNotNull(TEXT("The boss dead: his reward"), Container))
	{
		return false;
	}
	TestTrue(TEXT("... named so"), Container->DisplayName.EqualTo(ULevelGenSettings::Get().BossRewardName));
	TestEqual(TEXT("... of its rarity"), Container->LootRarity, Level.Builder->GetLayout().Rewards[Index].Quality);
	TestTrue(TEXT("The card lies there"), Card->GetCardState() == ELevelKeyCardState::Lying);
	const double Beside = FVector::Dist2D(Card->GetActorLocation(), Container->GetActorLocation());
	TestFalse(TEXT("... no piece of the level: clients get it replicated"), Level.Builder->GetPieces().Contains(Card));
	TestTrue(TEXT("... beside the reward, not in it"), Beside > 50.0 && Beside < Level.Builder->GetGeometry().TileSize * 0.5);

	const TWeakObjectPtr<const ALevelKeyCard> Old = Card;
	Level.Builder->GenerateAndBuild(8);
	TestTrue(TEXT("The next level has a card of its own"), !Old.IsValid() && Level.Builder->GetKeyCard()
		&& Level.Builder->GetKeyCard()->GetCardState() == ELevelKeyCardState::Absent);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaRewardNoWavesTest, "TypicalShooter.BossArena.Reward.NoWaves", RunBuildTest::Flags)
bool FBossArenaRewardNoWavesTest::RunTest(const FString& Parameters)
{
	const BossArenaTest::FNoWavesScope NoWaves;
	BossArenaTest::FBossLevel Level;
	const ALevelKeyCard* Card = Level.Builder->GetKeyCard();
	Level.BeatBoss();
	TestTrue(TEXT("Without enemies the card comes too"), Card && Card->GetCardState() == ELevelKeyCardState::Lying);
	return true;
}

#endif
