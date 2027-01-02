// Tests for what the beaten boss leaves (BossArena R7): the special reward at the arena's reward point and the key card that
// fell from him; the reward's rarity counts the way to the arena and the boss.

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
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena) || !TestNotNull(TEXT("Its reward point"), Point))
	{
		return false;
	}
	TestTrue(TEXT("Nothing before the fight"), !Point->GetContainer() && !Level.Builder->GetKeyCard());

	Level.CallBoss();
	const ALevelKeyCard* Card = Level.Builder->GetKeyCard();
	if (!TestNotNull(TEXT("The boss comes with the card"), Card))
	{
		return false;
	}
	TestTrue(TEXT("... on him"), Card->GetCardState() == ELevelKeyCardState::OnBoss && Cast<AKeyCardTestBoss>(Card->GetAttachParentActor()));

	Level.BeatBoss();
	const AItemsContainer* Container = Point->GetContainer();
	if (!TestNotNull(TEXT("The boss dead: his reward"), Container))
	{
		return false;
	}
	TestTrue(TEXT("... in a boss's container"), Container->IsA<ALevelTileTestBossContainer>());
	TestEqual(TEXT("... of its rarity"), Container->LootRarity, Level.Builder->GetLayout().Rewards[Index].Quality);
	TestTrue(TEXT("The card lies there"), Card->GetCardState() == ELevelKeyCardState::Lying);
	TestFalse(TEXT("... no piece of the level: clients get it replicated"), Level.Builder->GetPieces().Contains(Card));
	TestTrue(TEXT("... on the floor of the arena"), Level.Arena->GetCardFloor().FindCellFloor(Card->GetActorLocation()).IsSet());

	const TWeakObjectPtr<const ALevelKeyCard> Old = Card;
	Level.Builder->GenerateAndBuild(8);
	TestTrue(TEXT("It goes with its level"), !Old.IsValid() && !Level.Builder->GetKeyCard());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaRewardNoWavesTest, "TypicalShooter.BossArena.Reward.NoWaves", RunBuildTest::Flags)
bool FBossArenaRewardNoWavesTest::RunTest(const FString& Parameters)
{
	const BossArenaTest::FNoWavesScope NoWaves;
	BossArenaTest::FBossLevel Level;
	const int32 Index = BossArenaRewardTest::FindBossReward(Level.Builder->GetLayout());
	Level.BeatBoss();
	TestTrue(TEXT("Without enemies the reward comes too"), Index != INDEX_NONE && Level.Builder->GetRewardPoint(Index)->GetContainer());
	TestNull(TEXT("... but no card (KeyCard.NoBoss)"), Level.Builder->GetKeyCard());
	return true;
}

#endif
