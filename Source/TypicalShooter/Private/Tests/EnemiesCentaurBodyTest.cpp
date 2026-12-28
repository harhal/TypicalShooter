// Tests of the centaur boss's body as authored (BossCentaur R1, R2, R4): twice the player's height and under the ceiling, slow
// to turn, not staggered by hits.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LevelGen/LevelGenSettings.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSizeTest, "TypicalShooter.Enemies.Centaur.Body.TwiceThePlayer", ShootingTest::Flags)
bool FEnemiesCentaurSizeTest::RunTest(const FString& Parameters)
{
	const UClass* Class = CentaurTest::LoadBossClass();
	const ACharacter* Player = CentaurTest::GetPlayerDefaults();
	if (!TestNotNull(TEXT("BP_Boss_Centaur"), Class) || !TestNotNull(TEXT("The player's blueprint"), Player))
	{
		return false;
	}
	const AEnemyCentaur* Boss = Class->GetDefaultObject<AEnemyCentaur>();
	const float Half = Boss->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	const float Ratio = Half / Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	TestTrue(FString::Printf(TEXT("Twice the player's height (%.2f)"), Ratio), FMath::IsNearlyEqual(Ratio, 2.f, 0.1f));

	double Top = 0.0;
	double Bottom = 0.0;
	for (const FEnemyLookPart& Part : Boss->GetLook()->Look.Parts)
	{
		const FVector Extent = Part.Rotation.RotateVector(Part.Size * 0.5).GetAbs();
		Top = FMath::Max(Top, Part.Location.Z + Extent.Z);
		Bottom = FMath::Min(Bottom, Part.Location.Z - Extent.Z);
	}
	TestTrue(FString::Printf(TEXT("Stands on its hooves (%.0f)"), Bottom), FMath::IsNearlyEqual(Bottom, -Half, 5.0));
	TestTrue(FString::Printf(TEXT("The horns fit under a one layer ceiling (%.0f)"), Top + Half), Top > Half && Top + Half < ULevelGenSettings::Get().LayerHeight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTurnTest, "TypicalShooter.Enemies.Centaur.Body.TurnsSlowly", ShootingTest::Flags)
bool FEnemiesCentaurTurnTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	const ACharacter* PlayerDefaults = CentaurTest::GetPlayerDefaults();
	if (!TestNotNull(TEXT("The boss"), Boss) || !TestNotNull(TEXT("The player's blueprint"), PlayerDefaults))
	{
		return false;
	}
	// A player running round it an arm's length away gains on it.
	const float Reach = Boss->GetSimpleCollisionRadius() + 3.f * PlayerDefaults->GetSimpleCollisionRadius();
	const float PlayerRate = FMath::RadiansToDegrees(PlayerDefaults->GetCharacterMovement()->MaxWalkSpeed / Reach);
	TestTrue(FString::Printf(TEXT("The player gets behind it (%.0f against %.0f degrees a second)"), PlayerRate, Boss->GetCharacterMovement()->RotationRate.Yaw),
		Boss->GetCharacterMovement()->RotationRate.Yaw * 1.5f < PlayerRate);

	CentaurTest::SpawnPlayer(F, FVector(-1500.0, 10.0, 0.0));
	F.Tick(1.f);
	const auto GetTurned = [Boss]() { return FMath::Abs(FRotator::NormalizeAxis(Boss->GetActorRotation().Yaw)); };
	const double AfterSecond = GetTurned();
	TestTrue(FString::Printf(TEXT("After a second still far from facing the player behind it (%.0f)"), AfterSecond), AfterSecond > 5.0 && AfterSecond < 90.0);
	F.Tick(8.f);
	const FVector ToPlayer = FVector(-1500.0, 10.0, 0.0) - Boss->GetActorLocation();
	TestTrue(TEXT("It gets round in the end"), (Boss->GetActorForwardVector() | ToPlayer.GetSafeNormal2D()) > 0.9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurNoStaggerTest, "TypicalShooter.Enemies.Centaur.Body.HitsDoNotStagger", ShootingTest::Flags)
bool FEnemiesCentaurNoStaggerTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.2f);
	const float Health = Boss->GetHealth()->GetMaxHealth();
	// Into the last phase, where each takes more.
	for (int32 Hit = 0; Hit < 8; ++Hit)
	{
		EnemiesTest::Hit(Boss, Health * 0.1f);
		TestFalse(TEXT("Not staggered"), Boss->IsStaggered());
	}
	TestTrue(TEXT("It was wounded"), Boss->GetHealth()->GetHealth() < Health * 0.2f && !Boss->IsDead());
	TestFalse(TEXT("It does not retreat"), Boss->IsRetreating());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHeadTest, "TypicalShooter.Enemies.Centaur.Body.HeadIsArmoured", ShootingTest::Flags)
bool FEnemiesCentaurHeadTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.2f);
	// Through the head from the front, just under its top.
	const FVector Head = Boss->GetActorLocation() + FVector(0.0, 0.0, Boss->GetSimpleCollisionHalfHeight() - 30.0);
	TestNull(TEXT("A shot at the head meets no weak spot"),
		UEnemyWeakSpotComponent::FindHit(*Boss, Head + FVector(1000.0, 0.0, 0.0), -FVector::ForwardVector, 5.f));
	return true;
}

#endif
