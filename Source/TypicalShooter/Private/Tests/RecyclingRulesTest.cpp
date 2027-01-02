// What becomes of cargo and how a robot carries it (ServiceRobots R3, R15).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/RecyclingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingRulesProcessTest, "TypicalShooter.Recycling.Rules.WholeItemsComeOut", ShootingTest::Flags)
bool FRecyclingRulesProcessTest::RunTest(const FString& Parameters)
{
	const RecyclingTest::FKind Kind;
	TArray<FCargoUnits> Cargo = {{RecyclingTags::Cargo_Scrap, 2.5f}, {RecyclingTags::Cargo_Sulfur, 2.f}, {RecyclingTags::Cargo_Bone, 1.f}};
	TestTrue(TEXT("There is something to make"), Recycling::CanProcess(Cargo, Kind.Type->Outputs));
	TArray<Recycling::FMade> Made = Recycling::Process(Cargo, Kind.Type->Outputs);
	if (!TestEqual(TEXT("Two kinds of items come out"), Made.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("Two piles make two chrome"), Made[0].Item == Kind.Chrome.Get() && Made[0].Count == 2);
	TestTrue(TEXT("A bone makes a bone"), Made[1].Item == Kind.Bone.Get() && Made[1].Count == 1);
	TestTrue(TEXT("Half a pile waits, what has no output is gone"), Cargo.Num() == 1 && Cargo[0].Kind == RecyclingTags::Cargo_Scrap && FMath::IsNearlyEqual(Cargo[0].Amount, 0.5f));

	Recycling::Merge(Cargo, RecyclingTags::Cargo_Scrap, 0.5f);
	Made = Recycling::Process(Cargo, Kind.Type->Outputs);
	TestTrue(TEXT("The next half makes it whole"), Made.Num() == 1 && Made[0].Count == 1 && Cargo.IsEmpty());

	const TArray<FCargoUnits> Foreign = {{RecyclingTags::Cargo_Sulfur, 1.f}};
	TestFalse(TEXT("Cargo without an output"), Recycling::CanProcess(Foreign, Kind.Type->Outputs));
	TestFalse(TEXT("No cargo"), Recycling::CanProcess({}, Kind.Type->Outputs));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingCargoTest, "TypicalShooter.Recycling.Cargo.HoldsWhatFits", ShootingTest::Flags)
bool FRecyclingCargoTest::RunTest(const FString& Parameters)
{
	const RecyclingTest::FScene Scene;
	UCargoComponent& Cargo = Scene.MakeRobot();
	int32 Changes = 0;
	Cargo.GetChangedDelegate().AddLambda([&Changes] { ++Changes; });
	TestTrue(TEXT("Empty at first"), Cargo.IsEmpty() && Cargo.GetRoom() == 4.f);
	TestEqual(TEXT("It takes a pile"), Cargo.Add(RecyclingTags::Cargo_Scrap, 1.f), 1.f);
	TestEqual(TEXT("It takes a bone"), Cargo.Add(RecyclingTags::Cargo_Bone, 1.f), 1.f);
	TestEqual(TEXT("It takes only what fits"), Cargo.Add(RecyclingTags::Cargo_Scrap, 3.f), 2.f);
	TestTrue(TEXT("Full"), Cargo.IsFull());
	TestEqual(TEXT("A full one takes nothing"), Cargo.Add(RecyclingTags::Cargo_Bone, 1.f), 0.f);
	TestEqual(TEXT("Every change is told"), Changes, 3);
	const TArray<FCargoUnits> Taken = Cargo.TakeAll();
	TestTrue(TEXT("The same kind is one entry"), Taken.Num() == 2 && Taken[0].Amount == 3.f && Taken[1].Amount == 1.f);
	TestTrue(TEXT("Nothing is left"), Cargo.IsEmpty() && Changes == 4);
	return true;
}

#endif
