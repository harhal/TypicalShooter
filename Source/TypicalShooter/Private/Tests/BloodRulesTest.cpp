// The numbers of blood (BloodAndLeech R20): one's own blood is always at a loss, in the calculation and in the project's asset.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blood/BloodPouring.h"
#include "Misc/DataValidation.h"
#include "Tests/BloodTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodRulesAlwaysALossTest, "TypicalShooter.Blood.Rules.AlwaysALoss", ShootingTest::Flags)
bool FBloodRulesAlwaysALossTest::RunTest(const FString& Parameters)
{
	const BloodTest::FRulesScope Scope;
	const FBloodPrices Good = Scope.Rules->Prices;
	TestTrue(TEXT("Every way back heals less than any way out takes"), Good.IsComplete() && Good.IsAlwaysALoss());

	FBloodPrices Station = Good;
	Station.Station = Station.Bite;
	TestFalse(TEXT("A bite healed in full by the station is no loss"), Station.IsAlwaysALoss());
	FBloodPrices Injection = Good;
	Injection.Injection = Injection.Bite + 1.f;
	TestFalse(TEXT("An injection that heals more than a bite takes"), Injection.IsAlwaysALoss());
	FBloodPrices Donation = Good;
	Donation.Donation = Donation.Station - 1.f;
	TestFalse(TEXT("A donation cheaper than the station heals"), Donation.IsAlwaysALoss());
	FBloodPrices Empty = Good;
	Empty.Wound = 0.f;
	TestFalse(TEXT("A price is missing"), Empty.IsComplete());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodRulesPourTest, "TypicalShooter.Blood.Rules.RunsIntoTheNearestPuddle", ShootingTest::Flags)
bool FBloodRulesPourTest::RunTest(const FString& Parameters)
{
	const TArray<BloodPouring::FPuddle> Puddles = {
		{FVector(80.0, 0.0, 0.0), 0.5f}, {FVector(20.0, 0.0, 0.0), 0.75f}, {FVector(500.0, 0.0, 0.0), 0.f}};
	const BloodPouring::FResult Small = BloodPouring::Pour(Puddles, FVector::ZeroVector, 0.2f, 100.f);
	TestEqual(TEXT("The nearest takes it"), Small.Added[1], 0.2f);
	TestEqual(TEXT("The next one gets nothing"), Small.Added[0], 0.f);
	TestEqual(TEXT("Nothing is left"), Small.Left, 0.f);

	const BloodPouring::FResult Large = BloodPouring::Pour(Puddles, FVector::ZeroVector, 1.f, 100.f);
	TestEqual(TEXT("The nearest is filled to a portion"), Large.Added[1], 0.25f);
	TestEqual(TEXT("Then the next one"), Large.Added[0], 0.5f);
	TestEqual(TEXT("The far one gets nothing"), Large.Added[2], 0.f);
	TestEqual(TEXT("The rest is left"), Large.Left, 0.25f);
	TestTrue(TEXT("There are puddles close by"), Large.bPuddleNear);
	TestFalse(TEXT("Nothing close by"), BloodPouring::Pour(Puddles, FVector(0.0, 900.0, 0.0), 1.f, 100.f).bPuddleNear);
	return true;
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodRulesProjectTest, "TypicalShooter.Blood.Rules.ProjectRulesAreValid", ShootingTest::Flags)
bool FBloodRulesProjectTest::RunTest(const FString& Parameters)
{
	const UBloodRules* Rules = UBloodSettings::GetRules();
	if (!TestNotNull(TEXT("The project has rules of blood"), Rules))
	{
		return false;
	}
	FDataValidationContext Context;
	TestTrue(TEXT("They are valid"), Rules->IsDataValid(Context) != EDataValidationResult::Invalid);
	const ABloodPuddle* Puddle = Rules->PuddleClass ? Rules->PuddleClass.GetDefaultObject() : nullptr;
	TestTrue(TEXT("Their puddle is seen"), Puddle && Puddle->IsDataValid(Context) != EDataValidationResult::Invalid);
	for (const FDataValidationContext::FIssue& Issue : Context.GetIssues())
	{
		AddInfo(Issue.Message.ToString());
	}
	return true;
}
#endif

#endif
