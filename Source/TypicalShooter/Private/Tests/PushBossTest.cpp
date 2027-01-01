// The centaur boss as authored takes pushes and stun by the common rules (push and stun R9, R11-R11b): its resistance leaves nothing
// of a push, one with less is pushed up to its limit and stunned by the rest; hits with stun break any of its attacks, a phase
// makes the stun longer; a broken ram stuns at once whatever it resists.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRocketsAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyRocket.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushSettings.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/PushTestHits.h"

namespace PushBossTest
{
	struct FBossScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
		ACharacter* Player = nullptr;

		explicit FBossScene(const double Distance)
		{
			Player = CentaurTest::SpawnPlayer(F, FVector(Distance, 0.0, 0.0));
			if (Boss)
			{
				// Nobody leads it here: it would not even stand on the floor.
				Boss->GetCharacterMovement()->bRunPhysicsWithNoController = true;
				Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
			F.Tick(0.3f);
		}

		bool IsStunned() const { return Boss->GetStagger()->IsStunned() && Boss->IsStaggered(); }

		void Push(const float Strength) const
		{
			FPush Push;
			Push.Direction = FVector::RightVector;
			Push.Strength = Strength;
			Push.ApplyTo(*Boss);
		}

		int32 CountRockets() const
		{
			int32 Count = 0;
			for (TActorIterator<AEnemyRocket> It(F.World); It; ++It)
			{
				++Count;
			}
			return Count;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushBossStandsTest, "TypicalShooter.Push.BossStands", ShootingTest::Flags)
bool FPushBossStandsTest::RunTest(const FString& Parameters)
{
	using namespace PushBossTest;
	const FBossScene Resists(1500.0);
	if (!TestNotNull(TEXT("The boss"), Resists.Boss))
	{
		return false;
	}
	Resists.Boss->GetPushable()->Settings.PushResistance = 1.f;
	const FVector Stood = Resists.Boss->GetActorLocation();
	for (int32 Count = 0; Count < 10; ++Count)
	{
		Resists.Push(5000.f);
		Resists.F.Tick(0.05f);
	}
	TestTrue(TEXT("Full resistance: it stands"), Resists.Boss->GetActorLocation().Equals(Stood, 1.0));
	TestFalse(TEXT("... and what it absorbed is no stun"), Resists.Boss->IsStaggered());

	const FBossScene Weaker(1500.0);
	FPushableSettings& Settings = Weaker.Boss->GetPushable()->Settings;
	Settings.PushResistance = 0.5f;
	Settings.PushLimit = 200.f;
	const float PushTime = GetDefault<UPushSettings>()->Rules.PushDuration;
	Weaker.Push(1000.f);
	Weaker.F.Tick(PushTime + 0.2f);
	TestEqual(TEXT("With half of it: pushed up to its limit"), Weaker.Boss->GetActorLocation().Y, double(Settings.PushLimit * PushTime / 2.f), 5.0);
	TestFalse(TEXT("... the rest is too little to stun"), Weaker.Boss->IsStaggered());
	Weaker.F.Tick(1.f);
	const double Before = Weaker.Boss->GetActorLocation().Y;
	Weaker.Push(2.f * (Settings.PushLimit + 1.01f * Settings.StunThreshold));
	TestTrue(TEXT("Enough of what was not accepted stuns it"), Weaker.IsStunned());
	Weaker.F.Tick(PushTime + 0.2f);
	TestTrue(FString::Printf(TEXT("Stunned it is pushed all the same (%.0f cm)"), Weaker.Boss->GetActorLocation().Y - Before),
		Weaker.Boss->GetActorLocation().Y - Before > 30.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunsTheBossTest, "TypicalShooter.Push.Stun.StunsTheBoss", ShootingTest::Flags)
bool FPushStunsTheBossTest::RunTest(const FString& Parameters)
{
	using namespace PushBossTest;
	const TPair<FGameplayTag, double> Attacks[] = {{EnemyTags::Ability_Slam, 300.0}, {EnemyTags::Ability_Rockets, 1500.0}, {EnemyTags::Ability_Ram, 1500.0}};
	for (const TPair<FGameplayTag, double>& Attack : Attacks)
	{
		const FBossScene Scene(Attack.Value);
		if (!TestNotNull(TEXT("The boss"), Scene.Boss))
		{
			return false;
		}
		const FString Name = Attack.Key.ToString();
		TestTrue(Name + TEXT(": used"), Scene.Boss->GetAbilities()->Use(Attack.Key, Scene.Player));
		const UEnemyRocketsAbility* Rockets = Cast<UEnemyRocketsAbility>(Scene.Boss->GetAbilities()->Find(Attack.Key));
		for (float Time = 0.f; Rockets && Time < 5.f && Scene.CountRockets() == 0; Time += 0.05f)
		{
			Scene.F.Tick(0.05f);
		}
		Scene.F.Tick(0.5f);
		PushTest::HitWithStun(*Scene.Boss, 0.6f);
		TestTrue(Name + TEXT(": half the stun changes nothing"), Scene.Boss->GetAbilities()->IsUsing(Attack.Key) && !Scene.IsStunned());
		const int32 InFlight = Scene.CountRockets();
		PushTest::HitWithStun(*Scene.Boss, 0.6f);
		TestTrue(Name + TEXT(": enough stuns"), Scene.IsStunned() && !Scene.Boss->GetAbilities()->IsUsing(Attack.Key));
		TestEqual(Name + TEXT(": the bucket is down"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
		Scene.F.Tick(0.1f);
		TestTrue(Name + TEXT(": rockets in the air fly on"), Scene.CountRockets() == InFlight && (!Rockets || InFlight > 0));
		const FVector Stands = Scene.Boss->GetActorLocation();
		Scene.F.Tick(1.f);
		TestTrue(Name + TEXT(": it stands"), Scene.Boss->GetActorLocation().Equals(Stands, 5.0));
	}

	const FBossScene Third(300.0);
	const UHealthComponent* Health = Third.Boss->GetHealth();
	Third.Boss->GetHealth()->Lose(Health->GetMaxHealth() * (1.f - Third.Boss->GetPhases()->Later.Last().HealthShare) + 1.f);
	const float Duration = Third.Boss->GetPushable()->Settings.StunDuration;
	const float Scale = UEnemyPhasesComponent::Of(Third.Boss).StunScale;
	TestTrue(TEXT("The last phase has longer stuns"), Scale > 1.05f);
	PushTest::Stun(*Third.Boss);
	Third.F.Tick(Duration * Scale - 0.1f);
	TestTrue(TEXT("A stun by hits is longer too"), Third.IsStunned());
	Third.F.Tick(0.2f);
	TestFalse(TEXT("... and ends"), Third.IsStunned());
	const float Guard = GetDefault<UPushSettings>()->Rules.StunGuardTime;
	if (Guard > 0.f)
	{
		PushTest::Stun(*Third.Boss);
		TestFalse(TEXT("The guard begins after the longer stun"), Third.IsStunned());
		Third.F.Tick(0.5f * Guard);
		PushTest::Stun(*Third.Boss);
		TestFalse(TEXT("... and lasts"), Third.IsStunned());
	}
	Third.Boss->GetPushable()->Settings.StunResistance = 1.f;
	TestTrue(TEXT("What breaks a ram stuns past the guard and the resistance"), Third.Boss->GetPushable()->StunAtOnce() && Third.IsStunned());
	TestFalse(TEXT("... once"), Third.Boss->GetPushable()->StunAtOnce());
	Third.F.Tick(Duration * Scale + 0.1f);
	TestFalse(TEXT("... for the time of the phase"), Third.IsStunned());
	return true;
}

#endif
