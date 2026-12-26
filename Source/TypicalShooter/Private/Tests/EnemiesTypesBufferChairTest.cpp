// Tests for the rocking of the buffer's chair (Docs/Features/BufferBody.md R6, R10) in BP_Enemy_Buffer with ABP_WarManager: a hit
// leans the chair away from the shooter by its damage, a burst leans it further but never past a limit, the swings die out
// whatever the frame rate, what hangs on the chair is late.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesTypesBufferChairTest
{
	struct FRockedChair : RockedEnemies::TRocked<AEnemyBuffer>
	{
		FRockedChair(const FVector& Direction, const float Damage)
			: TRocked(EnemyTypesTestContent::Buffer, TEXT("chair"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairPushTest, "TypicalShooter.Enemies.Types.BufferChair.LeansAwayFromTheShooter", ShootingTest::Flags)
bool FEnemiesTypesBufferChairPushTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	const FRockedChair FromFront(FVector::BackwardVector, 5.f);
	TestTrue(TEXT("Both play the same pose before the hit shows"), FromFront.Turned(TEXT("chair")) < 0.1);
	FromFront.F.Tick(0.15f);
	const FVector Head = FromFront.Moved(TEXT("head"));
	TestTrue(FString::Printf(TEXT("Hit from the front: leans back (%s)"), *Head.ToString()), Head.X < -1.0 && FMath::Abs(Head.Y) < 0.5);
	TestTrue(TEXT("... around the chair's bottom"), FromFront.Moved(TEXT("chair")).IsNearlyZero(0.1));

	const FRockedChair FromLeft(FVector::RightVector, 5.f);
	FromLeft.F.Tick(0.15f);
	TestTrue(TEXT("Hit from the left: leans right"), FromLeft.Moved(TEXT("head")).Y > 1.0);

	const FRockedChair FromAbove(FVector::DownVector, 5.f);
	TestTrue(TEXT("Hit straight from above: no side to lean to"), FromAbove.Peak(0.5f) < 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairDamageTest, "TypicalShooter.Enemies.Types.BufferChair.MoreDamageLeansFurther", ShootingTest::Flags)
bool FEnemiesTypesBufferChairDamageTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	const double Light = FRockedChair(FVector::BackwardVector, 2.f).Peak(0.5f);
	const double Twice = FRockedChair(FVector::BackwardVector, 4.f).Peak(0.5f);
	TestTrue(FString::Printf(TEXT("A light hit rocks it (%.2f deg)"), Light), Light > 0.3);
	TestEqual(TEXT("Twice the damage, twice the lean"), Twice, 2.0 * Light, 0.1 * Twice);

	const FRockedChair Burst(FVector::BackwardVector, 2.f);
	double Lean = 0.0;
	for (int32 Shot = 0; Shot < 2; ++Shot)
	{
		Lean = FMath::Max(Lean, Burst.Peak(0.05f));
		Burst.Push(FVector::BackwardVector, 2.f);
	}
	Lean = FMath::Max(Lean, Burst.Peak(0.5f));
	TestTrue(FString::Printf(TEXT("A burst rocks it harder than one shot (%.1f > %.1f)"), Lean, Light), Lean > 2.0 * Light);
	const double Huge = FRockedChair(FVector::BackwardVector, 1000.f).Peak(1.f);
	TestTrue(FString::Printf(TEXT("Never past a limit (%.1f deg)"), Huge), Huge > Twice && Huge < 15.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairSettleTest, "TypicalShooter.Enemies.Types.BufferChair.SwingsBackAndSettles", ShootingTest::Flags)
bool FEnemiesTypesBufferChairSettleTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	const FRockedChair Chair(FVector::BackwardVector, 5.f);
	double Back = 0.0, Forth = 0.0;
	for (float Time = 0.f; Time < 1.2f; Time += RockedEnemies::Frame)
	{
		Chair.F.Tick(RockedEnemies::Frame, RockedEnemies::Frame);
		Back = FMath::Max(Back, -Chair.Moved(TEXT("spine_02")).X);
		Forth = FMath::Max(Forth, Chair.Moved(TEXT("spine_02")).X);
	}
	TestTrue(FString::Printf(TEXT("Swings back past the middle, weaker (%.1f, then %.1f cm)"), Back, Forth), Forth > 0.3 && Forth < Back);
	Chair.F.Tick(6.f);
	TestTrue(FString::Printf(TEXT("Settles (%.2f deg)"), Chair.Turned(TEXT("chair"))), Chair.Turned(TEXT("chair")) < 0.5);

	const double Smooth = FRockedChair(FVector::BackwardVector, 5.f).Peak(0.5f);
	const double Slow = FRockedChair(FVector::BackwardVector, 5.f).Peak(0.5f, 0.05f);
	TestTrue(FString::Printf(TEXT("The same swing at 20 frames per second (%.2f, %.2f deg)"), Smooth, Slow),
		Smooth > 0.5 && FMath::IsNearlyEqual(Smooth, Slow, 0.2 * Smooth));
	const FRockedChair Hitch(FVector::BackwardVector, 5.f);
	Hitch.F.Tick(1.5f, 1.5f);
	TestTrue(TEXT("A long hitch does not blow it up"), Hitch.Turned(TEXT("chair")) <= 1.2 * Smooth);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairLagTest, "TypicalShooter.Enemies.Types.BufferChair.FollowersAreLate", ShootingTest::Flags)
bool FEnemiesTypesBufferChairLagTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	const FRockedChair Chair(FVector::BackwardVector, 5.f);
	Chair.F.Tick(0.15f);
	const double Leaned = Chair.Turned(TEXT("chair"));
	TestTrue(FString::Printf(TEXT("The chair leaned (%.2f deg)"), Leaned), Leaned > 0.5);
	for (const TCHAR* Late : {TEXT("head"), TEXT("calf_r"), TEXT("tail_01")})
	{
		TestTrue(FString::Printf(TEXT("%s is late (%.2f of %.2f deg)"), Late, Chair.Turned(Late), Leaned), Chair.Turned(Late) < 0.8 * Leaned);
	}
	return true;
}

#endif
