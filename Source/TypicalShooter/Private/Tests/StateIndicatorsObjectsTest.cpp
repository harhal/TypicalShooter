// Tests for the lamp rows of mechanisms, shop offers, lifts and bonus elevators (StateIndicators R5, R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelMechanism.h"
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
	TestTrue(TEXT("An empty mechanism: no power"), Shows(Mechanism->GetIndicator(), S::NoPower));
	TestTrue(TEXT("The mechanism row is above its body"), Mechanism->GetIndicator() && Mechanism->GetIndicator()->GetRelativeLocation().Z > 120.f);
	Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("A soul: working"), Shows(Mechanism->GetIndicator(), S::Working));

	const FTransform OfferAt(FVector(500.f, 0.f, 0.f));
	ALevelShopOffer* Offer = World.SpawnActorDeferred<ALevelShopOffer>(ALevelShopOffer::StaticClass(), OfferAt);
	Offer->SetOffer(PowerSourceItems::MakeSoul(), {{EJunkKind::Scrap, 1}});
	Offer->FinishSpawning(OfferAt);
	TestTrue(TEXT("An offer waits for payment: no power"), Shows(Offer->GetIndicator(), S::NoPower));
	Offer->InventoryComponent->AddItem(JunkItems::Make(EJunkKind::Scrap), FHhAxialCoord(0, 0));
	TestTrue(TEXT("Sold: working"), Offer->IsSold() && Shows(Offer->GetIndicator(), S::Working));

	const FTransform LiftAt(FVector(2000.f, 0.f, 0.f));
	ALevelLift* Lift = World.SpawnActorDeferred<ALevelLift>(ALevelLift::StaticClass(), LiftAt);
	Lift->SetOpenings(1 << 0, 1 << 3);
	Lift->FinishSpawning(LiftAt);
	const TArray<UStateIndicatorComponent*> LiftRows = Lift->GetIndicators();
	TestTrue(TEXT("A lift: a working row per floor"), LiftRows.Num() == 2 && Shows(LiftRows[0], S::Working) && Shows(LiftRows[1], S::Working));
	if (LiftRows.Num() == 2)
	{
		TestTrue(TEXT("The lower row at the lower opening (face 0 = +X)"), LiftRows[0]->GetRelativeLocation().X > 0.f && LiftRows[0]->GetRelativeLocation().Z < Lift->Rise);
		TestTrue(TEXT("The upper row at the upper opening (face 3 = -X)"), LiftRows[1]->GetRelativeLocation().X < 0.f && LiftRows[1]->GetRelativeLocation().Z > Lift->Rise);
	}

	ALevelBonusElevator* Elevator = World.SpawnActor<ALevelBonusElevator>(FVector(-2000.f, 0.f, 0.f), FRotator::ZeroRotator);
	TestTrue(TEXT("Bonus elevators replicate (their state shows on clients)"), Elevator->GetIsReplicated());
	const FProperty* State = FindFProperty<FProperty>(ALevelBonusElevator::StaticClass(), TEXT("State"));
	TestTrue(TEXT("Its state replicates"), State && State->HasAnyPropertyFlags(CPF_Net));
	TestTrue(TEXT("Waiting for its puzzle: none (the puzzle row shows it)"), Shows(Elevator->GetIndicator(), S::Hidden));
	Elevator->Unlock();
	TestTrue(TEXT("Unlocked: working"), Shows(Elevator->GetIndicator(), S::Working));
	return true;
}

#endif
