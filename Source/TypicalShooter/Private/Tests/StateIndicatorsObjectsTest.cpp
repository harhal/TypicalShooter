// Tests for the lamp rows of mechanisms, shop offers and bonus elevators (StateIndicators R5, R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "PowerGrid/PowerSourceItems.h"
#include "Shop/JunkItems.h"
#include "Shop/LevelShopOffer.h"
#include "StateIndicators/StateIndicatorComponent.h"

namespace StateIndicatorsObjectsTest
{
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

	ALevelMechanism* Mechanism = World.SpawnActor<ALevelMechanism>(FVector(0.f, 0.f, 0.f), FRotator::ZeroRotator);
	TestTrue(TEXT("An empty mechanism can be used: working"), Shows(Mechanism->GetIndicator(), S::Working));
	TestTrue(TEXT("The mechanism row is above its body"), Mechanism->GetIndicator() && Mechanism->GetIndicator()->GetRelativeLocation().Z > 120.f);
	Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("A soul: working"), Shows(Mechanism->GetIndicator(), S::Working));
	Mechanism->GetStates()->SetNeedsPower(true);
	TestTrue(TEXT("Without its own power: no power"), Shows(Mechanism->GetIndicator(), S::NoPower));

	const FTransform OfferAt(FVector(500.f, 0.f, 0.f));
	ALevelShopOffer* Offer = World.SpawnActorDeferred<ALevelShopOffer>(ALevelShopOffer::StaticClass(), OfferAt);
	Offer->SetOffer(PowerSourceItems::MakeSoul(), {{EJunkKind::Scrap, 1}});
	Offer->FinishSpawning(OfferAt);
	TestTrue(TEXT("An offer waits for payment: no power"), Shows(Offer->GetIndicator(), S::NoPower));
	Offer->InventoryComponent->AddItem(JunkItems::Make(EJunkKind::Scrap), FHhAxialCoord(0, 0));
	TestTrue(TEXT("Sold: working"), Offer->IsSold() && Shows(Offer->GetIndicator(), S::Working));

	ALevelBonusElevator* Elevator = World.SpawnActor<ALevelBonusElevator>(FVector(-2000.f, 0.f, 0.f), FRotator::ZeroRotator);
	TestTrue(TEXT("Bonus elevators replicate (their state shows on clients)"), Elevator->GetIsReplicated());
	const FProperty* State = FindFProperty<FProperty>(ALevelBonusElevator::StaticClass(), TEXT("State"));
	TestTrue(TEXT("Its state replicates"), State && State->HasAnyPropertyFlags(CPF_Net));
	TestTrue(TEXT("Waiting for its puzzle: none (the puzzle row shows it)"), Shows(Elevator->GetIndicator(), S::Hidden));
	Elevator->GetStates()->SetNeedsPower(false);
	TestTrue(TEXT("Powered: working"), Shows(Elevator->GetIndicator(), S::Working));
	return true;
}

#endif
