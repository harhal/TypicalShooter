// Tests for the shop offer and the reward point (TileStates R23, R24): the offer awaits its price, the point its event's
// power; what was given out stays when the power is gone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "LevelTileTestActors.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "TileStatesTestActors.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesShopOfferTest, "TypicalShooter.TileStates.ShopAndReward.Offer", ShootingTest::Flags)
bool FTileStatesShopOfferTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture(true);
	ALevelShopOffer* Offer = Fixture.World->SpawnActorDeferred<ALevelShopOffer>(TileTestContent::GetSlotPrefab(ELevelSlotKind::ShopOffer), FTransform::Identity);
	Offer->SetOffer(GameItems::MakeSoul(), {{ItemTags::Item_Kind_Chrome, 2}});
	Offer->FinishSpawning(FTransform::Identity);
	const ULevelStateComponent* States = Offer->GetStates();
	TestTrue(TEXT("Not paid: awaits power"), States->GetState() == ETileState::AwaitingPower && !Offer->IsSold());
	TestTrue(TEXT("Its lamps tell"), LevelObjectLamps::GetStateRows(*Offer)[0]->GetState() == EStateIndicator::NoPower);
	Offer->InventoryComponent->AddItem(GameItems::MakeJunk(ItemTags::Item_Kind_Chrome), FHhAxialCoord(0, 0));
	TestEqual(TEXT("Junk goes in while it awaits"), Offer->InventoryComponent->GetPlacedItems().Num(), 1);
	TestEqual(TEXT("Half the price is not enough"), States->GetState(), ETileState::AwaitingPower);
	Offer->InventoryComponent->AddItem(GameItems::MakeJunk(ItemTags::Item_Kind_Chrome), FHhAxialCoord(1, 0));
	TestTrue(TEXT("Paid: ready"), States->GetState() == ETileState::Ready && Offer->IsSold());
	TestTrue(TEXT("Its lamps tell too"), LevelObjectLamps::GetStateRows(*Offer)[0]->GetState() == EStateIndicator::Working);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesRewardPointTest, "TypicalShooter.TileStates.ShopAndReward.RewardPoint", ShootingTest::Flags)
bool FTileStatesRewardPointTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	auto SpawnPoint = [&World](const float X)
	{
		return World.SpawnActor<ALevelTileTestRewardPodium>(FVector(X, 0.f, 0.f), FRotator::ZeroRotator)->FindComponentByClass<ULevelRewardPointComponent>();
	};
	ULevelRewardPointComponent* Base = SpawnPoint(300.f);
	ULevelRewardPointComponent* Extra = SpawnPoint(900.f);
	ALevelArena* Arena = World.SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), FTransform::Identity);
	FLevelArenaReward& Waiting = Arena->Rewards.AddDefaulted_GetRef();
	Waiting.Point = Base;
	Waiting.ContainerClass = ALevelTileTestContainer::StaticClass();
	Arena->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("The base reward awaits the won fight"), Base->GetStates().GetState(), ETileState::AwaitingPower);
	TestTrue(TEXT("That is its source"), Base->GetStates().GetSources().Contains(Arena->GetClearedPower()));
	TestFalse(TEXT("Nothing given yet"), Base->IsActivated());
	Arena->GetClearedPower()->SetPowering(true);
	TestTrue(TEXT("Cleared: the point gives it out"), Base->IsActivated() && Arena->GetRewardContainers().Contains(Base->GetContainer()));

	ATileStatesTestObject* Puzzle = World.SpawnActor<ATileStatesTestObject>();
	Extra->GetStates().AddSource(Puzzle->State);
	FLevelArenaReward Reward;
	Reward.Point = Extra;
	Reward.ContainerClass = ALevelTileTestContainer::StaticClass();
	Arena->GiveWhenPowered(Reward);
	TestFalse(TEXT("Awaits its puzzle"), Extra->IsActivated());
	Puzzle->State->SetPowering(true);
	const AItemsContainer* Given = Extra->GetContainer();
	TestNotNull(TEXT("Solved: given"), Given);
	Puzzle->State->SetPowering(false);
	TestTrue(TEXT("Power gone: the container stays"), IsValid(Given) && Extra->GetStates().GetState() == ETileState::AwaitingPower);
	Puzzle->State->SetPowering(true);
	TestTrue(TEXT("Power back: no second one"), Extra->GetContainer() == Given && Arena->GetRewardContainers().Num() == 2);
	return true;
}

#endif
