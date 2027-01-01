// What the leech tells its animation blueprint (LeechBody R8) and how it hangs on a player, without its assets.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/LeechBodyComponent.h"
#include "Tests/LeechTestFixture.h"

namespace LeechBodyTest
{
	bool Shows(const LeechTest::FScene& S, const ELeechBodyState State, const float Seconds)
	{
		return S.Until([&S, State] { return S.Leech->GetLeechBody()->GetState() == State; }, Seconds);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechBodyBiteTest, "TypicalShooter.Leech.Body.TellsTheBite", ShootingTest::Flags)
bool FLeechBodyBiteTest::RunTest(const FString& Parameters)
{
	using LeechBodyTest::Shows;
	LeechTest::FScene S;
	S.F.Tick(0.5f);
	S.SpawnPlayer(FVector(400.0, 0.0, 0.0));
	TestTrue(TEXT("Calm"), Shows(S, ELeechBodyState::Calm, 0.1f));
	S.Shoot(1.f);
	S.Use(EnemyTags::Ability_LeechBite);
	TestTrue(TEXT("Crouches"), Shows(S, ELeechBodyState::Crouch, 0.1f));
	TestTrue(TEXT("Jumps"), Shows(S, ELeechBodyState::Jump, 0.7f));
	TestTrue(TEXT("Hangs on the player"), Shows(S, ELeechBodyState::Hold, 1.f));
	const FVector Ahead = S.Leech->GetActorForwardVector();
	const FVector ToPlayer = (S.Player->GetActorLocation() - S.Leech->GetActorLocation()).GetSafeNormal2D();
	TestTrue(FString::Printf(TEXT("Face to the player (%.2f)"), Ahead.Dot(ToPlayer)), Ahead.Dot(ToPlayer) > 0.99);
	TestTrue(TEXT("Calm after the bite"), Shows(S, ELeechBodyState::Calm, 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechBodyHurtTest, "TypicalShooter.Leech.Body.TellsTheRest", ShootingTest::Flags)
bool FLeechBodyHurtTest::RunTest(const FString& Parameters)
{
	using LeechBodyTest::Shows;
	const LeechTest::FScene S;
	S.F.Tick(0.5f);
	S.Blood().Spill(FVector(100.0, 0.0, 50.0), 0.5f);
	S.Use(EnemyTags::Ability_Drink);
	TestTrue(TEXT("Drinks"), Shows(S, ELeechBodyState::Drink, 0.1f));
	S.Leech->GetStagger()->Stagger(0.3f);
	TestTrue(TEXT("Staggered"), Shows(S, ELeechBodyState::Stagger, 0.1f));
	S.Leech->GetStagger()->Stun(0.5f);
	TestTrue(TEXT("Stunned"), Shows(S, ELeechBodyState::Stun, 0.1f));
	TestTrue(TEXT("Calm again"), Shows(S, ELeechBodyState::Calm, 1.f));
	EnemiesTest::Hit(S.Leech, 1000.f);
	TestTrue(TEXT("Dead"), Shows(S, ELeechBodyState::Death, 0.05f));
	return true;
}

#endif
