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
	using D = ELevelDoorState;
	using E = ELevelBonusElevatorState;
	namespace M = StateIndicatorMapping;

	TestEqual(TEXT("Open doorway: no panel, no lamps"), M::ForDoor(D::Open, false, false), S::Hidden);
	TestEqual(TEXT("Auto door works"), M::ForDoor(D::Unlocked, false, false), S::Working);
	TestEqual(TEXT("Arena door outside the fight works"), M::ForDoor(D::Arena, false, false), S::Working);
	TestEqual(TEXT("Arena door during the fight"), M::ForDoor(D::Arena, true, false), S::Fight);
	TestEqual(TEXT("Sealed mechanism door"), M::ForDoor(D::Mechanism, false, false), S::NoPower);
	TestEqual(TEXT("Unsealed mechanism door"), M::ForDoor(D::Mechanism, false, true), S::Working);
	TestEqual(TEXT("Broken door"), M::ForDoor(D::Broken, false, false), S::Broken);
	TestEqual(TEXT("Reward room wall: puzzle row instead"), M::ForDoor(D::Secret, false, false), S::Hidden);
	TestEqual(TEXT("Opened reward room wall"), M::ForDoor(D::Secret, false, true), S::Hidden);
	TestEqual(TEXT("Bonus elevator door: puzzle row instead"), M::ForDoor(D::Elevator, false, false), S::Hidden);

	TestEqual(TEXT("Active mechanism"), M::ForMechanism(true), S::Working);
	TestEqual(TEXT("Mechanism without its resource"), M::ForMechanism(false), S::NoPower);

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
