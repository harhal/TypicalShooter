// Tests for the lamp rows of mechanisms, shop offers and bonus elevators (StateIndicators R5, R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "StateIndicators/StateIndicatorComponent.h"

namespace StateIndicatorsObjectsTest
{
	const UStateIndicatorComponent* Row(const AActor* Object)
	{
		const TArray<UStateIndicatorComponent*> Rows = LevelObjectLamps::GetStateRows(*Object);
		return Rows.Num() == 1 ? Rows[0] : nullptr;
	}

	bool Shows(const UStateIndicatorComponent* Row, const EStateIndicator State)
	{
		return Row && Row->GetState() == State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsObjectsTest, "TypicalShooter.StateIndicators.Objects", ShootingTest::Flags)
bool FStateIndicatorsObjectsTest::RunTest(const FString& Parameters)
{
	using namespace StateIndicatorsObjectsTest;
	using S = EStateIndicator;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;

	ALevelMechanism* Mechanism = TileTestContent::SpawnSlotObject<ALevelMechanism>(World, ELevelSlotKind::Mechanism);
	TestTrue(TEXT("An empty mechanism can be used: working"), Shows(Row(Mechanism), S::Working));
	TestTrue(TEXT("The mechanism row is above its body"), Row(Mechanism) && Row(Mechanism)->GetRelativeLocation().Z > 120.f);
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("A soul: working"), Shows(Row(Mechanism), S::Working));
	Mechanism->GetStates()->SetNeedsPower(true);
	TestTrue(TEXT("Without its own power: no power"), Shows(Row(Mechanism), S::NoPower));

	const FTransform OfferAt(FVector(500.f, 0.f, 0.f));
	ALevelShopOffer* Offer = World.SpawnActorDeferred<ALevelShopOffer>(TileTestContent::GetSlotPrefab(ELevelSlotKind::ShopOffer), OfferAt);
	Offer->SetOffer(GameItems::MakeSoul(), {{ItemTags::Item_Kind_Chrome, 1}});
	Offer->FinishSpawning(OfferAt);
	TestTrue(TEXT("An offer waits for payment: no power"), Shows(Row(Offer), S::NoPower));
	Offer->InventoryComponent->AddItem(GameItems::MakeJunk(ItemTags::Item_Kind_Chrome), FHhAxialCoord(0, 0));
	TestTrue(TEXT("Sold: working"), Offer->IsSold() && Shows(Row(Offer), S::Working));
	return true;
}

#endif
