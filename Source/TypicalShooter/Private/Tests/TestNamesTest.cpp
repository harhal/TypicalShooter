// Every automation test of the project runs (Docs/Testing.md): a test named like a group of other tests (X next to X.Y)
// is hidden by the automation framework and never runs, so every test name must be a leaf.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTestNamesLeavesTest, "TypicalShooter.Tests.NamesAreLeaves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTestNamesLeavesTest::RunTest(const FString& Parameters)
{
	TArray<FAutomationTestInfo> Tests;
	FAutomationTestFramework::Get().GetValidTestNames(Tests);
	TArray<FString> Names;
	for (const FAutomationTestInfo& Test : Tests)
	{
		const FString Name = Test.GetFullTestPath();
		if (Name.StartsWith(TEXT("TypicalShooter")) || Name.StartsWith(TEXT("HarhalHexagonalGrid.")))
		{
			Names.Add(Name);
		}
	}
	TestTrue(TEXT("The project's tests are registered"), Names.Num() > 0);
	for (const FString& Name : Names)
	{
		const FString Group = Name + TEXT(".");
		const FString* Child = Names.FindByPredicate([&Group](const FString& Other) { return Other.StartsWith(Group); });
		TestNull(FString::Printf(TEXT("%s is a leaf (%s hides it)"), *Name, Child ? **Child : TEXT("")), Child);
	}
	return true;
}

#endif
