// Tests for staggering (enemy tactics R3): enough damage within a short window interrupts the enemy's attack, takes its
// attack token and stops it for a moment; then a cooldown. Pure meter + the enemy / controller reaction.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/Tactics/EnemyStagger.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTacticsStaggerTest
{
	constexpr EAutomationTestFlags PureFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** 25 % of max health within 1 s staggers for 0.8 s, then 2 s cooldown. */
	FEnemyStaggerSettings Settings()
	{
		FEnemyStaggerSettings Out;
		Out.Threshold = 0.25f;
		Out.Window = 1.f;
		Out.Duration = 0.8f;
		Out.Cooldown = 2.f;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesStaggerMeterTest, "TypicalShooter.Enemies.Tactics.Stagger.Meter",
	EnemiesTacticsStaggerTest::PureFlags)
bool FEnemiesStaggerMeterTest::RunTest(const FString& Parameters)
{
	const FEnemyStaggerSettings S = EnemiesTacticsStaggerTest::Settings();
	FEnemyStaggerMeter Meter;
	TestFalse(TEXT("10 of 100: no"), Meter.AddDamage(10.f, 100.f, 0.0, S));
	TestFalse(TEXT("+10 within the window (20): no"), Meter.AddDamage(10.f, 100.f, 0.5, S));
	TestTrue(TEXT("+10 within the window (30): staggered"), Meter.AddDamage(10.f, 100.f, 0.9, S));
	TestTrue(TEXT("Staggered during the duration"), Meter.IsStaggered(1.5));
	TestFalse(TEXT("Over after the duration"), Meter.IsStaggered(1.8));

	TestFalse(TEXT("Cooldown: a big hit does not stagger again"), Meter.AddDamage(50.f, 100.f, 2.5, S));
	TestTrue(TEXT("After the cooldown it does"), Meter.AddDamage(50.f, 100.f, 4.0, S));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesStaggerWindowTest, "TypicalShooter.Enemies.Tactics.Stagger.Window",
	EnemiesTacticsStaggerTest::PureFlags)
bool FEnemiesStaggerWindowTest::RunTest(const FString& Parameters)
{
	FEnemyStaggerSettings S = EnemiesTacticsStaggerTest::Settings();
	FEnemyStaggerMeter Meter;
	TestFalse(TEXT("20"), Meter.AddDamage(20.f, 100.f, 0.0, S));
	TestFalse(TEXT("The first hit left the window: 20 again"), Meter.AddDamage(20.f, 100.f, 1.5, S));

	S.bEnabled = false;
	FEnemyStaggerMeter Off;
	TestFalse(TEXT("Disabled: never"), Off.AddDamage(1000.f, 100.f, 0.0, S));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesStaggerEnemyTest, "TypicalShooter.Enemies.Tactics.Stagger.Enemy", ShootingTest::Flags)
bool FEnemiesStaggerEnemyTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::AddNavigation(F);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Enemy->GetController());
	APlayerController* PlayerController = F.World->SpawnActor<APlayerController>();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Player = F.World->SpawnActor<ACharacter>(FVector(700.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	PlayerController->Possess(Player);
	UEnemyStaggerComponent* Stagger = Enemy->FindComponentByClass<UEnemyStaggerComponent>();
	if (!TestNotNull(TEXT("AI controller"), Controller) || !TestNotNull(TEXT("Stagger component"), Stagger))
	{
		return false;
	}
	const auto Step = [&]()
	{
		Controller->UpdateTarget();
		Controller->UpdatePosition(TestEnemies::StandSettings());
		Controller->UpdateFire();
		F.Tick(1.f / 60.f);
	};
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Step();
	}
	const UEnemyDirectorSubsystem* Director = F.World->GetSubsystem<UEnemyDirectorSubsystem>();
	if (!TestTrue(TEXT("Lone enemy fires with the token"), Enemy->IsFiring() && Director->HasAttackToken(Enemy)))
	{
		return false;
	}

	// A hit for a third of its health within the window.
	EnemiesTest::Hit(Enemy, Enemy->GetHealth()->GetMaxHealth() / 3.f);
	TestTrue(TEXT("Staggered"), Enemy->IsStaggered());
	TestFalse(TEXT("Attack interrupted"), Enemy->IsFiring());
	const FVector Where = Enemy->GetActorLocation();
	for (int32 Frame = 0; Frame < int32(Stagger->Settings.Duration * 60.f) - 6; ++Frame)
	{
		Step();
		if (Enemy->IsFiring() || Director->HasAttackToken(Enemy))
		{
			AddError(TEXT("Fired or got the token while staggered"));
			return false;
		}
	}
	TestEqual(TEXT("State: staggered"), Controller->GetTacticalState(), EEnemyTacticalState::Staggered);
	TestTrue(TEXT("Stands still"), FVector::Dist2D(Enemy->GetActorLocation(), Where) < 10.f);

	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Step();
	}
	TestFalse(TEXT("Recovered"), Enemy->IsStaggered());
	TestEqual(TEXT("Picks its point again: reason staggered"), Controller->GetLastRepositionReason(), EEnemyRepositionReason::Staggered);
	TestNotEqual(TEXT("No longer staggered state"), Controller->GetTacticalState(), EEnemyTacticalState::Staggered);
	return true;
}

#endif
