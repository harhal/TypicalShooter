// Tests for which state each level object's lamp row shows (StateIndicators R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "StateIndicators/StateIndicatorMapping.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsMappingTest, "TypicalShooter.StateIndicators.Mapping", ShootingTest::Flags)
bool FStateIndicatorsMappingTest::RunTest(const FString& Parameters)
{
	using S = EStateIndicator;
	using T = ETileState;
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

	TestEqual(TEXT("Sealed exit"), M::ForExit(T::Sealed, false), S::Fight);
	TestEqual(TEXT("Exit without power"), M::ForExit(T::AwaitingPower, false), S::NoPower);
	TestEqual(TEXT("Ready exit"), M::ForExit(T::Ready, false), S::Working);
	TestEqual(TEXT("It waits for players"), M::ForExit(T::Ready, true), S::Waiting);
	TestEqual(TEXT("Sealed while it waits"), M::ForExit(T::Sealed, true), S::Fight);
	return true;
}

#endif
