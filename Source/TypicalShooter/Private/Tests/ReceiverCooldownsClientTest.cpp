// Cooldowns of the receiver slots as a client sees them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Tests/PowerGridTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReceiverCooldownsClientTest, "TypicalShooter.PowerGrid.CooldownRemainingWithinDuration", ShootingTest::Flags)
bool FReceiverCooldownsClientTest::RunTest(const FString& Parameters)
{
	// A client's estimate of the server time lags at first (no game state yet: local time): a cooldown must not look
	// longer than it is, and one of zero length (the starting reload) not at all.
	FReceiverCooldown Cooldown;
	Cooldown.EndTime = 10.12;
	Cooldown.Duration = 0.f;
	TestEqual(TEXT("A zero length cooldown is over"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 10.0), 0.f);
	Cooldown.EndTime = 12.0;
	Cooldown.Duration = 4.f;
	TestEqual(TEXT("A lagging clock: at most the duration"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 7.0), 4.f);
	TestEqual(TEXT("In time: the time left"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 10.5), 1.5f, 0.001f);
	TestEqual(TEXT("Past the end: 0"), UReceiverCooldownsComponent::GetRemainingAt(Cooldown, 13.0), 0.f);
	return true;
}

#endif
