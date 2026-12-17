// Tests for which state each level object's lamp row shows (StateIndicators R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "StateIndicators/StateIndicatorMapping.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsMappingTest, "TypicalShooter.StateIndicators.Mapping", ShootingTest::Flags)
bool FStateIndicatorsMappingTest::RunTest(const FString& Parameters)
{
	using S = EStateIndicator;
	using T = ETileState;
	using E = ELevelBonusElevatorState;
	namespace M = StateIndicatorMapping;

	TestEqual(TEXT("A ready door works"), M::ForDoor(T::Ready, false), S::Working);
	TestEqual(TEXT("A ready door that stays open: no panel, no lamps"), M::ForDoor(T::Ready, true), S::Hidden);
	for (const bool bStaysOpen : {false, true})
	{
		TestEqual(TEXT("Sealed door"), M::ForDoor(T::Sealed, bStaysOpen), S::Fight);
		TestEqual(TEXT("Door without power"), M::ForDoor(T::AwaitingPower, bStaysOpen), S::NoPower);
		TestEqual(TEXT("Broken door"), M::ForDoor(T::Broken, bStaysOpen), S::Broken);
	}

	TestEqual(TEXT("A ready mechanism, empty or not"), M::ForState(T::Ready), S::Working);
	TestEqual(TEXT("A mechanism without power"), M::ForState(T::AwaitingPower), S::NoPower);

	TestEqual(TEXT("Offer waits for payment"), M::ForShopOffer(false), S::NoPower);
	TestEqual(TEXT("Sold offer"), M::ForShopOffer(true), S::Working);

	TestEqual(TEXT("Closed exit"), M::ForExit(false), S::Fight);
	TestEqual(TEXT("Open exit"), M::ForExit(true), S::Working);

	TestEqual(TEXT("Elevator waits for its puzzle"), M::ForBonusElevator(E::Waiting), S::Hidden);
	TestEqual(TEXT("The cab brings the boss"), M::ForBonusElevator(E::Arriving), S::Working);
	TestEqual(TEXT("Boss fight"), M::ForBonusElevator(E::Launched), S::Fight);
	TestEqual(TEXT("Boss beaten"), M::ForBonusElevator(E::Open), S::Working);
	return true;
}

#endif
