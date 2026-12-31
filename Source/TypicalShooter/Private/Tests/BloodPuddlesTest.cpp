// Wounds leave blood on the floor (BloodAndLeech R1-R3): how much, where it runs together, what spills nothing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/BloodTestFixture.h"
#include "TypicalShooterCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesWoundTest, "TypicalShooter.Blood.Puddles.WoundSpills", ShootingTest::Flags)
bool FBloodPuddlesWoundTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	B.Hurt(10.f);
	TestEqual(TEXT("A wound leaves a puddle"), B.Portions(), TArray<float>{0.4f});
	const TArray<ABloodPuddle*> Puddles = B.Blood().GetPuddles();
	TestTrue(TEXT("On the floor under the wounded one"), !Puddles.IsEmpty() && Puddles[0]->GetActorLocation().Equals(FVector::ZeroVector, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesSmallWoundsTest, "TypicalShooter.Blood.Puddles.SmallWoundsAddUp", ShootingTest::Flags)
bool FBloodPuddlesSmallWoundsTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	B.Hurt(3.f);
	TestEqual(TEXT("A scratch leaves nothing"), B.Portions().Num(), 0);
	B.Hurt(3.f);
	TestEqual(TEXT("Two of them leave a puddle"), B.Portions().Num(), 1);
	TestEqual(TEXT("With the blood of both"), B.Total(), 6.f / 25.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesMergeTest, "TypicalShooter.Blood.Puddles.MergeUpToAPortion", ShootingTest::Flags)
bool FBloodPuddlesMergeTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	B.Hurt(10.f);
	B.MoveTo(FVector(50.0, 0.0, 0.0));
	B.Hurt(10.f);
	TestEqual(TEXT("Blood close by runs into the puddle"), B.Portions().Num(), 1);
	TestEqual(TEXT("It holds both"), B.Total(), 0.8f, 0.001f);
	B.Hurt(10.f);
	TestEqual(TEXT("A full puddle takes no more: a second one"), B.Portions().Num(), 2);
	TestEqual(TEXT("The first is full"), B.Portions()[0], 1.f, 0.001f);
	TestEqual(TEXT("Nothing is lost"), B.Total(), 1.2f, 0.001f);
	B.MoveTo(FVector(1000.0, 0.0, 0.0));
	B.Hurt(10.f);
	TestEqual(TEXT("Far away there is a new one"), B.Portions().Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesLimitTest, "TypicalShooter.Blood.Puddles.OldestGoesAway", ShootingTest::Flags)
bool FBloodPuddlesLimitTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	const int32 Limit = B.Scope.Rules->MaxPuddles;
	for (int32 Index = 0; Index < Limit; ++Index)
	{
		B.MoveTo(FVector(300.0 * Index, 0.0, 0.0));
		B.Hurt(10.f);
	}
	const TArray<ABloodPuddle*> Before = B.Blood().GetPuddles();
	TestEqual(TEXT("As many as allowed"), Before.Num(), Limit);
	B.MoveTo(FVector(0.0, 1000.0, 0.0));
	B.Hurt(10.f);
	const TArray<ABloodPuddle*> After = B.Blood().GetPuddles();
	TestEqual(TEXT("Still as many"), After.Num(), Limit);
	TestTrue(TEXT("The oldest is gone, the next one lies"), !After.Contains(Before[0]) && After.Contains(Before[1]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesNoSpillTest, "TypicalShooter.Blood.Puddles.GivenAwaySpillsNothing", ShootingTest::Flags)
bool FBloodPuddlesNoSpillTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	B.Health->Lose(100.f);
	TestEqual(TEXT("The health is gone"), B.Health->GetHealth(), 900.f);
	TestEqual(TEXT("No blood on the floor"), B.Portions().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesNoFloorTest, "TypicalShooter.Blood.Puddles.NoFloorNoPuddle", ShootingTest::Flags)
bool FBloodPuddlesNoFloorTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	B.MoveTo(FVector(0.0, 0.0, 2000.0));
	B.Hurt(10.f);
	TestEqual(TEXT("The floor is too far down"), B.Portions().Num(), 0);
	B.MoveTo(FVector::ZeroVector);
	B.Hurt(10.f);
	TestEqual(TEXT("Back on the floor it bleeds for both wounds"), B.Total(), 0.8f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodPuddlesPlayerTest, "TypicalShooter.Blood.Puddles.PlayerBleeds", ShootingTest::Flags)
bool FBloodPuddlesPlayerTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("The player has the bleeding component"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UBleedingComponent>());
	return true;
}

#endif
