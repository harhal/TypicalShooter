// Tests of the centaur's phases (BossCentaur R18-R21, R26): by health and never back, an attack goes on through the change, the
// second fires more and rams sooner, the third is open: the body takes more, the tanks hold less, pauses are short, a stun is long.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRocketsAbility.h"
#include "Enemies/Abilities/EnemySlamAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Enemies/Types/EnemyRocket.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

namespace EnemiesCentaurPhasesTest
{
	struct FScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = nullptr;
		ACharacter* Player = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FScene(const FVector& PlayerAt)
		{
			Boss = CentaurTest::Spawn(F, false);
			Player = CentaurTest::SpawnPlayer(F, PlayerAt);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
			Receiver->MaxDurability = 1000.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
		}

		bool IsReady(FAutomationTestBase& Test) const
		{
			return Test.TestNotNull(TEXT("The boss"), Boss) && Test.TestEqual(TEXT("It has three phases"), Boss->GetPhases()->Later.Num(), 2);
		}

		/** Wounds the boss down to where Phase begins. */
		void Enter(const int32 Phase) const
		{
			const UHealthComponent* Health = Boss->GetHealth();
			Boss->GetHealth()->Lose(Health->GetHealth() - Health->GetMaxHealth() * Boss->GetPhases()->Later[Phase - 1].HealthShare + 1.f);
		}

		float CooldownLeftAfter(const FGameplayTag Ability) const
		{
			Boss->GetAbilities()->Use(Ability, Player);
			Boss->GetAbilities()->Cancel(Ability);
			const UEnemyAbility* Used = Boss->GetAbilities()->Find(Ability);
			return Used->GetCooldownTimeRemaining(Used->GetCurrentActorInfo());
		}

		/** From the first swing to the last blow. */
		static float GetBlowsTime(const UEnemySlamAbility& Slam) { return Slam.Blows * (Slam.WindUpTime + Slam.BlowPause) - Slam.BlowPause; }

		UEnemyTankComponent* GetTank() const { return FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankLeft")); }

		void HitTank(const float Amount) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			IShotDamageReceiver::FindOnActor(Boss)->ReceiveShotDamage(Damage, FHitResult(Boss, GetTank(), GetTank()->GetComponentLocation(), FVector::UpVector));
		}

		/** Rockets of one storm at a player who stands still. */
		int32 CountStorm() const
		{
			const UEnemyRocketsAbility* Rockets = CastChecked<UEnemyRocketsAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Rockets));
			TSet<const AEnemyRocket*> Seen;
			Boss->GetAbilities()->Use(EnemyTags::Ability_Rockets, Player);
			for (float Time = 0.f; Time < Rockets->WindUpTime + Rockets->LandingDelay + Rockets->LandingSpread + 0.5f; Time += 0.1f)
			{
				F.Tick(0.1f);
				for (TActorIterator<AEnemyRocket> It(F.World); It; ++It)
				{
					Seen.Add(*It);
				}
			}
			return Seen.Num();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPhasesChooseTest, "TypicalShooter.Enemies.Phases.ByHealthOneWay", ShootingTest::Flags)
bool FEnemiesPhasesChooseTest::RunTest(const FString& Parameters)
{
	TArray<FEnemyPhase> Later;
	Later.AddDefaulted(2);
	Later[0].HealthShare = 0.6f;
	Later[1].HealthShare = 0.2f;
	TestEqual(TEXT("Whole: the first"), EnemyPhases::Choose(Later, 1.f, 0), 0);
	TestEqual(TEXT("Just above the mark: still"), EnemyPhases::Choose(Later, 0.61f, 0), 0);
	TestEqual(TEXT("At the mark: the second"), EnemyPhases::Choose(Later, 0.6f, 0), 1);
	TestEqual(TEXT("A big wound skips one"), EnemyPhases::Choose(Later, 0.1f, 0), 2);
	TestEqual(TEXT("Healed: no way back"), EnemyPhases::Choose(Later, 1.f, 1), 1);
	TestEqual(TEXT("No later phases: the first"), EnemyPhases::Choose({}, 0.1f, 0), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPhasesAttackTest, "TypicalShooter.Enemies.Centaur.Phases.BegunAttackGoesOn", ShootingTest::Flags)
bool FEnemiesCentaurPhasesAttackTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurPhasesTest::FScene Scene(FVector(300.0, 0.0, 0.0));
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	const UEnemySlamAbility* Slam = CastChecked<UEnemySlamAbility>(Scene.Boss->GetAbilities()->Find(EnemyTags::Ability_Slam));
	TestTrue(TEXT("It swings"), Scene.Boss->GetAbilities()->Use(EnemyTags::Ability_Slam, Scene.Player));
	Scene.F.Tick(Slam->WindUpTime * 0.5f);
	Scene.HitTank(Scene.GetTank()->GetHealthLeft() + 1.f);
	TestTrue(TEXT("A tank exploded"), Scene.GetTank()->HasExploded());
	TestEqual(TEXT("That alone leads to the second phase"), Scene.Boss->GetPhases()->GetPhase(), 1);
	TestTrue(TEXT("The slam goes on"), Slam->IsActive());
	Scene.F.Tick(Scene.GetBlowsTime(*Slam) + Slam->RecoverTime);
	TestTrue(TEXT("... to its end"), !Slam->IsActive() && Slam->WasCompleted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPhasesSecondTest, "TypicalShooter.Enemies.Centaur.Phases.SecondFiresMoreAndSooner", ShootingTest::Flags)
bool FEnemiesCentaurPhasesSecondTest::RunTest(const FString& Parameters)
{
	int32 Rockets[2] = {};
	float Storm[2] = {};
	float Ram[2] = {};
	for (const int32 Phase : {0, 1})
	{
		const EnemiesCentaurPhasesTest::FScene Scene(FVector(1500.0, 0.0, 0.0));
		if (!Scene.IsReady(*this))
		{
			return false;
		}
		if (Phase > 0)
		{
			Scene.Enter(Phase);
		}
		TestEqual(TEXT("The phase"), Scene.Boss->GetPhases()->GetPhase(), Phase);
		Ram[Phase] = Scene.CooldownLeftAfter(EnemyTags::Ability_Ram);
		Rockets[Phase] = Scene.CountStorm();
		Scene.F.Tick(15.f);
		Storm[Phase] = Scene.CooldownLeftAfter(EnemyTags::Ability_Rockets);
	}
	TestTrue(FString::Printf(TEXT("More rockets (%d, %d)"), Rockets[0], Rockets[1]), Rockets[1] > Rockets[0] && Rockets[0] > 0);
	TestTrue(FString::Printf(TEXT("The next storm sooner (%.1f, %.1f)"), Storm[0], Storm[1]), Storm[1] < Storm[0] && Storm[1] > 0.f);
	TestTrue(FString::Printf(TEXT("The next ram sooner (%.1f, %.1f)"), Ram[0], Ram[1]), Ram[1] < Ram[0] && Ram[1] > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPhasesThirdTest, "TypicalShooter.Enemies.Centaur.Phases.ThirdIsOpen", ShootingTest::Flags)
bool FEnemiesCentaurPhasesThirdTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurPhasesTest::FScene Scene(FVector(300.0, 0.0, 0.0));
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	const float TankFull = Scene.GetTank()->GetHealthLeft();
	TestTrue(TEXT("In armour"), CentaurTest::IsInArmour(*Scene.Boss));
	Scene.HitTank(TankFull * 0.7f);
	Scene.Enter(2);
	TestEqual(TEXT("The third phase"), Scene.Boss->GetPhases()->GetPhase(), 2);
	TestFalse(TEXT("The armour fell off"), CentaurTest::IsInArmour(*Scene.Boss));
	const float TankLeft = Scene.GetTank()->GetHealthLeft();
	TestTrue(TEXT("Less is left of the tank, it does not blow up by itself"), TankLeft > 0.f && TankLeft < TankFull * 0.29f && !Scene.GetTank()->HasExploded());

	const UHealthComponent* Health = Scene.Boss->GetHealth();
	float Before = Health->GetHealth();
	EnemiesTest::Hit(Scene.Boss, 10.f);
	TestTrue(TEXT("The body takes more"), Before - Health->GetHealth() > 10.5f);
	Before = Health->GetHealth();
	Scene.HitTank(10.f);
	TestEqual(TEXT("A hit on the tank wounds as ever"), Before - Health->GetHealth(), 10.f, 0.01f);
	TestEqual(TEXT("... and takes as much of the tank"), TankLeft - Scene.GetTank()->GetHealthLeft(), 10.f, 0.01f);

	UEnemyAbility* Slam = Scene.Boss->GetAbilities()->Find(EnemyTags::Ability_Slam);
	const UEnemySlamAbility* Numbers = CastChecked<UEnemySlamAbility>(Slam);
	Scene.Boss->GetAbilities()->Use(EnemyTags::Ability_Slam, Scene.Player);
	Scene.F.Tick(Scene.GetBlowsTime(*Numbers) + Numbers->RecoverTime * 0.95f);
	TestTrue(TEXT("The pause after a slam is shorter"), !Slam->IsActive() && Slam->WasCompleted());

	Scene.Boss->GetPushable()->StunAtOnce();
	Scene.F.Tick(Scene.Boss->GetPushable()->Settings.StunDuration * 1.05f);
	TestTrue(TEXT("A stun is longer"), Scene.Boss->IsStaggered());
	Scene.F.Tick(Scene.Boss->GetPushable()->Settings.StunDuration);
	TestFalse(TEXT("... but ends"), Scene.Boss->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPhasesStormTest, "TypicalShooter.Enemies.Centaur.Phases.StormSparesFullHealth", ShootingTest::Flags)
bool FEnemiesCentaurPhasesStormTest::RunTest(const FString& Parameters)
{
	for (const int32 Phase : {1, 2})
	{
		const EnemiesCentaurPhasesTest::FScene Scene(FVector(1500.0, 0.0, 0.0));
		if (!Scene.IsReady(*this))
		{
			return false;
		}
		Scene.Enter(Phase);
		const ACharacter* Defaults = CentaurTest::GetPlayerDefaults();
		const UEnemyRocketsAbility* Rockets = CastChecked<UEnemyRocketsAbility>(Scene.Boss->GetAbilities()->Find(EnemyTags::Ability_Rockets));
		const int32 Rings = Rockets->ZoneRings + UEnemyPhasesComponent::Of(Scene.Boss).ExtraRocketRings;
		const float Way = Rockets->CellRadius * UE_SQRT_3 * UE_SQRT_3 * 0.5f * Rings + Rockets->RocketClass->GetDefaultObject<AEnemyRocket>()->BlastRadius;
		TestTrue(TEXT("There is time to run out of the wider zone"), Defaults && Way < Defaults->GetCharacterMovement()->MaxWalkSpeed * Rockets->LandingDelay);
		Scene.CountStorm();
		const float Lost = Scene.Receiver->MaxDurability - Scene.Receiver->GetDurability();
		TestTrue(FString::Printf(TEXT("Who stands through a storm of phase %d is hurt (%.0f) and lives"), Phase, Lost), Lost > 0.f && Lost < 100.f);
	}
	return true;
}

#endif
