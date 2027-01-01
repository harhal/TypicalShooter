// A stunned enemy (push and stun R7-R9, R12, R13): what it does breaks off, it neither walks nor turns nor attacks until the time
// of its type is over, whatever damage it takes; damage alone builds nothing up; it cannot be kept stunned, but is still pushed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushSettings.h"
#include "Tests/EnemyTypeTreeFixture.h"
#include "Tests/LeechTestFixture.h"
#include "Tests/PushTestHits.h"

namespace PushStunTest
{
	bool IsStunned(const AEnemyCharacter& Enemy)
	{
		const UEnemyStaggerComponent* Stagger = Enemy.GetStagger();
		return Stagger->IsStunned() && Stagger->IsStaggered();
	}

	/** An enemy of Type busy with Ability against a player in front of it. */
	void TestBreaks(FAutomationTestBase& Test, const TCHAR* Type, const TCHAR* State, const FGameplayTag Ability, const float Distance)
	{
		EnemyTypeTree::FRunning R(Type);
		R.SpawnPlayer(Distance);
		const FString Name(Type);
		if (!Test.TestTrue(Name + TEXT(" attacks"), R.Reaches(State, 5.f) && R.Enemy->GetAbilities()->IsUsing(Ability)))
		{
			return;
		}
		const float Duration = R.Enemy->GetPushable()->Settings.StunDuration;
		PushTest::Stun(*R.Enemy);
		Test.TestTrue(Name + TEXT(" is stunned"), IsStunned(*R.Enemy));
		Test.TestFalse(Name + TEXT(": the attack is broken"), R.Enemy->GetAbilities()->IsUsing(Ability));
		R.F.Tick(0.1f);
		Test.TestFalse(Name + TEXT(": the token is given up"), R.F.World->GetSubsystem<UEnemyDirectorSubsystem>()->HasAttackToken(R.Enemy));

		// Behind it: awake it would turn round.
		R.F.Tick(0.3f);
		R.Player->SetActorLocation(R.Enemy->GetActorLocation() - Distance * R.Enemy->GetActorForwardVector() + FVector(0.0, 30.0, 0.0));
		const FTransform Stood = R.Enemy->GetActorTransform();
		R.F.Tick(Duration * 0.4f);
		EnemiesTest::Hit(R.Enemy, R.Enemy->GetHealth()->GetMaxHealth() * 0.4f);
		R.F.Tick(Duration * 0.6f - 0.5f);
		Test.TestTrue(Name + TEXT(": damage does not wake it"), IsStunned(*R.Enemy) && R.Enemy->GetHealth()->GetHealth() < R.Enemy->GetHealth()->GetMaxHealth());
		Test.TestTrue(Name + TEXT(" neither walked nor turned"), R.Enemy->GetActorTransform().Equals(Stood, 1.0));
		R.F.Tick(0.2f);
		Test.TestFalse(Name + TEXT(": over in time, the damage made it no longer"), R.Enemy->IsStaggered() || R.Enemy->GetStagger()->IsStunned());
		R.F.Tick(1.5f);
		Test.TestFalse(Name + TEXT(" turns to the player again"), R.Enemy->GetActorRotation().Equals(Stood.Rotator(), 5.0));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunBreaksTest, "TypicalShooter.Push.Stun.BreaksWhatItDoes", ShootingTest::Flags)
bool FPushStunBreaksTest::RunTest(const FString& Parameters)
{
	using namespace PushStunTest;
	TestBreaks(*this, EnemyTypesTestContent::Summoner, TEXT("Ritual"), EnemyTags::Ability_Ritual, 1200.f);
	TestBreaks(*this, EnemyTypesTestContent::Caster, TEXT("Mark"), EnemyTags::Ability_Mark, 1200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunLeechTest, "TypicalShooter.Push.Stun.LeechLetsGo", ShootingTest::Flags)
bool FPushStunLeechTest::RunTest(const FString& Parameters)
{
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("Leech"));
	if (!TestNotNull(TEXT("BP_Enemy_Leech"), Class))
	{
		return false;
	}
	LeechTest::FScene S(Class);
	S.SpawnPlayer(FVector(500.0, 0.0, 0.0));
	S.F.Tick(0.5f);
	S.Shoot(1.f);
	if (!TestTrue(TEXT("It hangs on the player"), S.Until([&S] { return S.Leech->GetAttachParentActor() == S.Player; }, 10.f)))
	{
		return false;
	}
	PushTest::Stun(*S.Leech);
	TestTrue(TEXT("Stunned"), PushStunTest::IsStunned(*S.Leech));
	TestNull(TEXT("It let go"), S.Leech->GetAttachParentActor());
	S.F.Tick(1.f);
	const FVector Lies = S.Leech->GetActorLocation();
	TestTrue(TEXT("It fell to the floor"), Lies.Z < S.Leech->GetSimpleCollisionHalfHeight() + 5.0);
	S.F.Tick(S.Leech->GetPushable()->Settings.StunDuration - 1.5f);
	TestTrue(TEXT("It lies there without a bite"), PushStunTest::IsStunned(*S.Leech) && FVector::Dist(Lies, S.Leech->GetActorLocation()) < 1.0 && S.InTank() == 0.f);
	TestTrue(TEXT("Then it moves again"), S.Until([&] { return FVector::Dist2D(Lies, S.Leech->GetActorLocation()) > 30.0; }, 15.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushLeechJumpTest, "TypicalShooter.Push.MovesTheLeapingLeech", ShootingTest::Flags)
bool FPushLeechJumpTest::RunTest(const FString& Parameters)
{
	LeechTest::FScene S;
	S.SpawnPlayer(FVector(550.0, 0.0, 0.0));
	S.Leech->GetPushable()->Settings.PushLimit = 800.f;
	S.F.Tick(0.5f);
	S.Shoot(1.f);
	S.Use(EnemyTags::Ability_LeechBite);
	if (!TestTrue(TEXT("It leaps"), S.Until([&S] { return S.Leech->GetCharacterMovement()->IsFlying(); }, 2.f)))
	{
		return false;
	}
	const double Before = S.Leech->GetActorLocation().Y;
	FPush Push;
	Push.Direction = FVector::RightVector;
	Push.Strength = 800.f;
	Push.ApplyTo(*S.Leech);
	S.F.Tick(0.15f);
	const double InFlight = S.Leech->GetActorLocation().Y - Before;
	TestTrue(FString::Printf(TEXT("Pushed aside in the leap (%.0f cm)"), InFlight), InFlight > 60.0);
	S.Leech->GetAbilities()->Cancel(EnemyTags::Ability_LeechBite);
	S.F.Tick(0.15f);
	const double After = S.Leech->GetActorLocation().Y - Before;
	TestTrue(FString::Printf(TEXT("... and further when the leap breaks off (%.0f cm)"), After), After > InFlight + 20.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunDamageTest, "TypicalShooter.Push.Stun.IgnoresHealthDamage", ShootingTest::Flags)
bool FPushStunDamageTest::RunTest(const FString& Parameters)
{
	using namespace PushStunTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	FPushableSettings& Settings = Enemy->GetPushable()->Settings;
	Settings.StunThreshold = 500.f;
	Settings.StunDuration = 3.f;
	const float MaxHealth = Enemy->GetHealth()->GetMaxHealth();

	PushTest::HitWithStun(*Enemy, 0.9f);
	TestFalse(TEXT("Not enough stun yet"), Enemy->IsStaggered());
	EnemiesTest::Hit(Enemy, MaxHealth * 0.5f);
	TestTrue(TEXT("Damage staggers it as ever"), Enemy->IsStaggered());
	TestFalse(TEXT("... and does not stun"), Enemy->GetStagger()->IsStunned());
	PushTest::HitWithStun(*Enemy, 0.2f);
	TestTrue(TEXT("The rest of the stun does, staggered or not"), IsStunned(*Enemy));

	EnemiesTest::Hit(Enemy, MaxHealth * 10.f);
	TestTrue(TEXT("Killed"), Enemy->IsDead());
	TestFalse(TEXT("Death ends the stun"), Enemy->GetStagger()->IsStunned());
	PushTest::Stun(*Enemy);
	TestFalse(TEXT("The dead are not stunned"), Enemy->GetStagger()->IsStunned());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunGuardTest, "TypicalShooter.Push.Stun.CannotBeKept", ShootingTest::Flags)
bool FPushStunGuardTest::RunTest(const FString& Parameters)
{
	using namespace PushStunTest;
	const float Guard = GetDefault<UPushSettings>()->Rules.StunGuardTime;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	FPushableSettings& Settings = Enemy->GetPushable()->Settings;
	Settings.PushLimit = 300.f;
	Settings.StunThreshold = 500.f;
	Settings.StunDuration = 2.f;
	F.Tick(0.3f);

	FPush Push;
	Push.Direction = FVector::RightVector;
	Push.Strength = Settings.PushLimit + Settings.StunThreshold;
	Push.ApplyTo(*Enemy);
	TestTrue(TEXT("What a push has over the limit stuns"), IsStunned(*Enemy));
	F.Tick(1.f);
	TestTrue(TEXT("... and it is moved by the rest"), Enemy->GetActorLocation().Y > 30.0);

	// Under fire without a pause.
	const double Before = Enemy->GetActorLocation().Y;
	float Stunned = 1.f;
	float Free = 0.f;
	for (float Time = 0.f; Time < 1.f + 0.9f * Guard; Time += 0.1f)
	{
		Push.ApplyTo(*Enemy);
		F.Tick(0.1f);
		(IsStunned(*Enemy) ? Stunned : Free) += 0.1f;
	}
	TestEqual(TEXT("The stun is no longer"), Stunned, Settings.StunDuration, 0.25f);
	TestTrue(TEXT("It is free for the whole guard"), Guard <= 0.f || Free > 0.7f * Guard);
	TestTrue(TEXT("It is pushed all along"), Enemy->GetActorLocation().Y > Before + 100.0);
	F.Tick(0.2f * Guard);
	Push.ApplyTo(*Enemy);
	TestTrue(TEXT("After the guard it can be stunned again"), IsStunned(*Enemy));
	return true;
}

#endif
