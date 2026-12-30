// The place of a reward decides its container, the container's blueprint its loot (LootGeneration R12, R13, R17). Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildFragment.h"
#include "Items/ItemDefinition.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelRewardContainers.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "LevelTileTestActors.h"
#include "Loot/LootTable.h"
#include "Misc/DataValidation.h"
#include "RunBuildTestFixture.h"
#include "Tests/ItemBuildTestFixture.h"

namespace LevelRewardContainersTest
{
	const UItemDefinition* MakeItem(const TCHAR* RoleName)
	{
		UItemDefinition* Item = NewObject<UItemDefinition>();
		FItemBuild_ItemFragment Build;
		Build.Roles.AddTag(ItemBuildFixture::Role(RoleName));
		Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Build));
		return Item;
	}

	int32 CountErrors(const ULevelRewardContainers& Containers)
	{
		FDataValidationContext Context;
		Containers.IsDataValid(Context);
		return Context.GetNumErrors();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRewardContainersPickTest, "TypicalShooter.LevelRooms.RewardContainers.Pick", RunBuildTest::Flags)
bool FLevelRewardContainersPickTest::RunTest(const FString& Parameters)
{
	ULevelRewardContainers* Containers = NewObject<ULevelRewardContainers>();
	const TSoftClassPtr<AItemsContainer> Often(ALevelTileTestContainer::StaticClass());
	const TSoftClassPtr<AItemsContainer> Rarely(ALevelTileTestBossContainer::StaticClass());
	const TSoftClassPtr<AItemsContainer> Never(AItemsContainer::StaticClass());
	Containers->SmallArena = {{Often, 3.f}, {Rarely, 1.f}, {Never, 0.f}};
	Containers->Boss = {{Rarely, 1.f}};
	TMap<TSoftClassPtr<AItemsContainer>, int32> Counts;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const TSoftClassPtr<AItemsContainer> Picked = Containers->PickContainer(ELevelRewardPlace::SmallArena, Seed);
		TestTrue(TEXT("Same seed, same container"), Picked == Containers->PickContainer(ELevelRewardPlace::SmallArena, Seed));
		++Counts.FindOrAdd(Picked);
	}
	TestTrue(TEXT("By weight"), Counts.FindRef(Often) > Counts.FindRef(Rarely) && Counts.FindRef(Rarely) > 0);
	TestEqual(TEXT("Nothing without a weight"), Counts.FindRef(Never), 0);
	TestTrue(TEXT("Every place has its own"), Containers->PickContainer(ELevelRewardPlace::Boss, 1) == Rarely);
	TestTrue(TEXT("A place without containers"), Containers->PickContainer(ELevelRewardPlace::BigArena, 1).IsNull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRewardContainersValidTest, "TypicalShooter.LevelRooms.RewardContainers.Validation", RunBuildTest::Flags)
bool FLevelRewardContainersValidTest::RunTest(const FString& Parameters)
{
	using namespace LevelRewardContainersTest;
	ULevelRewardContainers* Containers = NewObject<ULevelRewardContainers>();
	TestEqual(TEXT("Every place needs a container"), CountErrors(*Containers), static_cast<int32>(ELevelRewardPlace::Count));
	const FLevelContainerEntry NoLoot{TSoftClassPtr<AItemsContainer>(AItemsContainer::StaticClass()), 1.f};
	Containers->BigArena = Containers->SmallArena = Containers->Upgraded = Containers->RewardRoom = Containers->Boss = {NoLoot};
	TestEqual(TEXT("... one with a loot table"), CountErrors(*Containers), static_cast<int32>(ELevelRewardPlace::Count));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRewardContainersPlaceTest, "TypicalShooter.LevelRooms.RewardContainers.GivenByPlace", RunBuildTest::Flags)
bool FLevelRewardContainersPlaceTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelRewardContainers* Containers = NewObject<ULevelRewardContainers>();
	const auto Only = [](UClass* Class) { return TArray<FLevelContainerEntry>{{TSoftClassPtr<AItemsContainer>(Class), 1.f}}; };
	Containers->BigArena = Only(ALevelTileTestContainer::StaticClass());
	Containers->SmallArena = Only(ALevelTileTestSmallArenaContainer::StaticClass());
	Containers->Upgraded = Containers->RewardRoom = Only(ALevelTileTestBonusContainer::StaticClass());
	Containers->Boss = Only(ALevelTileTestBossContainer::StaticClass());
	Biome->RewardContainers = Containers;
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	TSet<UClass*> Seen;
	for (const ALevelArena* Arena : Builder->GetArenas())
	{
		for (const FLevelArenaReward& Reward : Arena->Rewards)
		{
			const int32 Index = Layout.Rewards.IndexOfByPredicate([&](const FLevelRewardSpot& Spot)
			{
				return LevelSeeds::MakeContainerSeed(Layout.Seed, static_cast<int32>(&Spot - Layout.Rewards.GetData())) == Reward.Seed;
			});
			if (!TestTrue(TEXT("The reward is one of the layout's"), Layout.Rewards.IsValidIndex(Index)))
			{
				continue;
			}
			const FLevelRewardSpot& Spot = Layout.Rewards[Index];
			const UClass* Expected = Spot.Kind == ELevelRewardKind::Boss ? ALevelTileTestBossContainer::StaticClass()
				: Spot.Kind != ELevelRewardKind::Base ? ALevelTileTestBonusContainer::StaticClass()
				: Layout.Blocks[Spot.Block].Kind == ELevelRoomKind::BigArena ? ALevelTileTestContainer::StaticClass()
				: ALevelTileTestSmallArenaContainer::StaticClass();
			UClass* Class = Reward.ContainerClass.Get();
			TestTrue(FString::Printf(TEXT("Reward %d: the container of its place"), Index), Class == Expected);
			Seen.Add(Class);
		}
	}
	TestTrue(TEXT("The level has several places"), Seen.Num() > 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRewardContainersShopTest, "TypicalShooter.LevelRooms.ShopSkipsClosedAreas", RunBuildTest::Flags)
bool FLevelRewardContainersShopTest::RunTest(const FString& Parameters)
{
	using namespace LevelRewardContainersTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULootTable* Table = NewObject<ULootTable>(Biome);
	Table->ItemCount = FLootIntRange(1, 1);
	Table->Templates.AddDefaulted_GetRef().Template = MakeItem(TEXT("Shield"));
	Table->Templates.AddDefaulted_GetRef().Template = MakeItem(TEXT("Power"));
	Biome->ShopLootTable = Table;
	ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	int32 Offered = 0;
	for (int32 Seed = 1; Seed <= 8; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		for (const ALevelShopOffer* Offer : Builder->GetShopOffers())
		{
			if (const FItemBuild_ItemFragment* Build = Offer->GetGoods().GetFragmentOfType<FItemBuild_ItemFragment>())
			{
				++Offered;
				TestFalse(TEXT("No shield while nobody has its slot"), Build->Roles.HasTagExact(ItemBuildFixture::Role(TEXT("Shield"))));
			}
		}
	}
	TestTrue(TEXT("Something is on sale"), Offered > 0);
	return true;
}

#endif
