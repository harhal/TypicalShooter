// Tests for what the summoner's body tells its animation (summoner body R8, R10, R11): in a bare world its state follows the
// ritual, the stagger and the death, and a hit tells where the shot flew in the summoner's own space; in Play In Editor as a
// listen server the client's copy is told the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/SummonerBodyListener.h"
#include "Tests/TestMaps.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemiesTypesSummonerBodyTest
{
	constexpr float Frame = 1.f / 60.f;
	using EState = ESummonerBodyState;

	/** A shot flying along Direction. */
	void Shoot(AEnemySummoner& Summoner, const FVector& Direction, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		FHitResult Hit(&Summoner, nullptr, Summoner.GetActorLocation(), -Direction);
		Hit.TraceStart = Summoner.GetActorLocation() - 100.0 * Direction;
		Hit.TraceEnd = Summoner.GetActorLocation() + 100.0 * Direction;
		IShotDamageReceiver::FindOnActor(&Summoner)->ReceiveShotDamage(Damage, Hit);
	}

	/** Listener, if any, is there before the summoner begins play. */
	AEnemySummoner* Spawn(UWorld& World, const FTransform& Transform, USummonerBodyListener* Listener = nullptr)
	{
		AEnemySummoner* Summoner = World.SpawnActorDeferred<AEnemySummoner>(ATestEnemySummoner::StaticClass(), Transform, nullptr,
			nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Listener)
		{
			Listener->Listen(*Summoner->GetBody());
		}
		Summoner->FinishSpawning(Transform);
		return Summoner;
	}

	struct FNetState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemySummoner> Summoner;
		TStrongObjectPtr<USummonerBodyListener> Client{NewObject<USummonerBodyListener>()};
		double StepStarted = 0.0;
		bool bFailed = false;

		static APawn* ClientPlayer()
		{
			const UWorld* World = NetPIETest::FindWorld(NM_Client);
			const APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
			return Local && NetPIETest::FindWorld(NM_ListenServer) ? Local->GetPawn() : nullptr;
		}

		/** Held in the air near the client's player, looking along Y, without its AI. */
		bool SpawnNearClient()
		{
			const FVector Near = ClientPlayer()->GetActorLocation() + FVector(300.0, 0.0, 50.0);
			Summoner = Spawn(*NetPIETest::FindWorld(NM_ListenServer), FTransform(FRotator(0.f, 90.f, 0.f), Near));
			Summoner->DetachFromControllerPendingDestroy();
			Summoner->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return true;
		}

		bool ListenOnClient() const
		{
			TActorIterator<AEnemySummoner> It(NetPIETest::FindWorld(NM_Client));
			if (!It || !It->HasActorBegunPlay())
			{
				return false;
			}
			Client->Listen(*It->GetBody());
			return true;
		}

		bool StartRitual() const
		{
			return Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, NetPIETest::FindWorld(NM_ListenServer)->GetFirstPlayerController()->GetPawn());
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FNetState>& State, const FString& What, const double Timeout,
		TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = !State->bFailed && Condition();
			if (!bDone && !State->bFailed && Now - State->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (the client was told %d states, %d hits)"), Timeout, *What,
					State->Client->States.Num(), State->Client->Hits.Num()));
				State->bFailed = true;
			}
			if (bDone || State->bFailed)
			{
				State->StepStarted = 0.0;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyStatesTest, "TypicalShooter.Enemies.Types.SummonerBody.States", ShootingTest::Flags)
bool FEnemiesTypesSummonerBodyStatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerBodyTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TStrongObjectPtr<USummonerBodyListener> Told(NewObject<USummonerBodyListener>());
	AEnemySummoner* Summoner = Spawn(*F.World, FTransform(FVector(0.0, 0.0, 100.0)), Told.Get());
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	const auto State = [Summoner]() { return Summoner->GetBody()->GetState(); };
	const UEnemyRitualAbility* Ability = TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual);
	const auto Ritual = [&F, Summoner, Target]()
	{
		Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
		F.Tick(0.1f);
	};
	F.Tick(0.1f);
	TestEqual(TEXT("Calm"), State(), EState::Calm);
	TestTrue(TEXT("Just appeared: told at once, without a transition"), Told->Instants == TArray<bool>({true}));

	Ritual();
	TestEqual(TEXT("Holds the ritual"), State(), EState::Ritual);
	F.Tick(Ability->RitualTime);
	TestEqual(TEXT("Done: summons"), State(), EState::Summon);
	F.Tick(Ability->Cooldown);
	Ritual();
	Summoner->StopAttack();
	F.Tick(0.1f);
	TestEqual(TEXT("Broken"), State(), EState::RitualBreak);
	F.Tick(Ability->Cooldown);
	Ritual();
	EnemiesTest::Hit(Summoner, 0.4f * Summoner->GetHealth()->GetMaxHealth());
	F.Tick(0.1f);
	TestEqual(TEXT("Staggered out of the ritual"), State(), EState::Stagger);
	F.Tick(Summoner->GetStagger()->Settings.Duration + 0.1f);
	TestEqual(TEXT("Then calm: the break is not shown late"), State(), EState::Calm);
	EnemiesTest::Hit(Summoner, 10000.f);
	F.Tick(0.05f);
	TestEqual(TEXT("Dead"), State(), EState::Death);

	TestTrue(TEXT("Told every change once"), Told->States == TArray<EState>({EState::Calm, EState::Ritual, EState::Summon,
		EState::Ritual, EState::RitualBreak, EState::Ritual, EState::Stagger, EState::Calm, EState::Death}));
	TestEqual(TEXT("Only the first one instant"), Told->Instants.FindLast(true), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyHitTest, "TypicalShooter.Enemies.Types.SummonerBody.HitsAreTold", ShootingTest::Flags)
bool FEnemiesTypesSummonerBodyHitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerBodyTest;
	const ShootingTest::FWorldFixture F(true);
	const TStrongObjectPtr<USummonerBodyListener> Told(NewObject<USummonerBodyListener>());
	AEnemySummoner* Summoner = Spawn(*F.World, FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.0, 0.0, 100.0)), Told.Get());
	F.Tick(Frame, Frame);
	Summoner->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	EnemiesTest::Hit(Summoner, 5.f); // damage without a hit: a floor zone, a hack
	TestEqual(TEXT("Damage from nowhere tells nothing"), Told->Hits.Num(), 0);
	Shoot(*Summoner, FVector::ForwardVector, 5.f); // it looks along Y: the shot flies to its left
	if (TestEqual(TEXT("One hit told"), Told->Hits.Num(), 1))
	{
		TestTrue(FString::Printf(TEXT("... to its left (%s)"), *Told->Hits[0].ToString()), Told->Hits[0].Equals(FVector::LeftVector, 0.01));
		TestEqual(TEXT("... with its damage"), Told->Damages[0], 5.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyReplicatesTest, "TypicalShooter.Enemies.Types.SummonerBody.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesSummonerBodyReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerBodyTest;
	const TSharedRef<FNetState> State = MakeShared<FNetState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("A listen server with a client"), 30.0, []() { return FNetState::ClientPlayer() != nullptr; });
	WaitUntil(this, State, TEXT("A summoner near the client's player"), 1.0, [State]() { return State->SpawnNearClient(); });
	WaitUntil(this, State, TEXT("The client has its copy"), 10.0, [State]() { return State->ListenOnClient(); });
	WaitUntil(this, State, TEXT("A ritual"), 5.0, [State]() { return State->StartRitual(); });
	WaitUntil(this, State, TEXT("The client is told of the ritual"), 5.0, [State]()
	{
		return State->Client->States.Contains(EState::Ritual);
	});
	WaitUntil(this, State, TEXT("A heavy shot"), 1.0, [State]()
	{
		Shoot(*State->Summoner, FVector::ForwardVector, 0.4f * State->Summoner->GetHealth()->GetMaxHealth());
		return true;
	});
	WaitUntil(this, State, TEXT("The client is told of the hit, to its left, and of the stagger"), 5.0, [State]()
	{
		return State->Client->Hits.ContainsByPredicate([](const FVector& Hit) { return Hit.Equals(FVector::LeftVector, 0.05); })
			&& State->Client->States.Contains(EState::Stagger);
	});
	WaitUntil(this, State, TEXT("... and of the death"), 5.0, [State]()
	{
		EnemiesTest::Hit(State->Summoner.Get(), State->Summoner->IsDead() ? 0.f : 10000.f);
		return State->Client->States.Contains(EState::Death);
	});
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
