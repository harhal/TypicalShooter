#include "Tests/EnemyBodyStateScenarios.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBodyStateListener.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemyBodyStateScenariosPrivate
{
	using EnemyBodyStateScenarios::FType;
	using EState = EEnemyBodyState;

	UEnemyBodyStateComponent* BodyOf(const AEnemyCharacter& Enemy)
	{
		return Enemy.FindComponentByClass<UEnemyBodyStateComponent>();
	}

	/** A shot flying along Direction. */
	void Shoot(AEnemyCharacter& Enemy, const FVector& Direction, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		FHitResult Hit(&Enemy, nullptr, Enemy.GetActorLocation(), -Direction);
		Hit.TraceStart = Enemy.GetActorLocation() - 100.0 * Direction;
		Hit.TraceEnd = Enemy.GetActorLocation() + 100.0 * Direction;
		IShotDamageReceiver::FindOnActor(&Enemy)->ReceiveShotDamage(Damage, Hit);
	}

	/** Listener, if any, is there before the enemy begins play. */
	AEnemyCharacter* Spawn(UWorld& World, const FType& Type, const FTransform& Transform, UEnemyBodyStateListener* Listener = nullptr)
	{
		AEnemyCharacter* Enemy = World.SpawnActorDeferred<AEnemyCharacter>(Type.Class, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Listener && BodyOf(*Enemy))
		{
			Listener->Listen(*BodyOf(*Enemy));
		}
		Enemy->FinishSpawning(Transform);
		return Enemy;
	}

	struct FNetState
	{
		FType Type;
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemyCharacter> Enemy;
		TStrongObjectPtr<UEnemyBodyStateListener> Client{NewObject<UEnemyBodyStateListener>()};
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
			Enemy = Spawn(*NetPIETest::FindWorld(NM_ListenServer), Type, FTransform(FRotator(0.f, 90.f, 0.f), Near));
			Enemy->DetachFromControllerPendingDestroy();
			Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return true;
		}

		bool ListenOnClient() const
		{
			for (TActorIterator<AEnemyCharacter> It(NetPIETest::FindWorld(NM_Client), Type.Class); It; ++It)
			{
				if (It->HasActorBegunPlay())
				{
					Client->Listen(*BodyOf(**It));
					return true;
				}
			}
			return false;
		}

		/** Against the client's player, who is near and in sight. */
		bool Use() const
		{
			APawn* Target = nullptr;
			for (TActorIterator<APlayerController> It(NetPIETest::FindWorld(NM_ListenServer)); It; ++It)
			{
				if (!It->IsLocalController())
				{
					Target = It->GetPawn();
				}
			}
			return Target && Enemy->GetAbilities()->Use(Type.Ability, Target);
		}
	};

	void WaitUntil(FAutomationTestBase& Test, const TSharedRef<FNetState>& State, const FString& What, const double Timeout,
		TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = !State->bFailed && Condition();
			if (!bDone && !State->bFailed && Now - State->StepStarted > Timeout)
			{
				Test.AddError(FString::Printf(TEXT("Not within %.0f s: %s (the client was told %d states, %d hits)"), Timeout, *What,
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

	void EndPlay(const TSharedRef<FNetState>& State)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		EnemyWavesTestGuard::RestoreEnemyWaves();
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
		{
			State->Saved.Apply();
			return true;
		}));
	}

	bool HasBody(FAutomationTestBase& Test, const FType& Type)
	{
		return Test.TestNotNull(TEXT("A body that tells its states"), BodyOf(*Type.Class.GetDefaultObject()));
	}
}

bool EnemyBodyStateScenarios::TestStates(FAutomationTestBase& Test, const FType& Type)
{
	using namespace EnemyBodyStateScenariosPrivate;
	if (!HasBody(Test, Type))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TStrongObjectPtr<UEnemyBodyStateListener> Told(NewObject<UEnemyBodyStateListener>());
	AEnemyCharacter* Enemy = Spawn(*F.World, Type, FTransform(FVector(0.0, 0.0, 100.0)), Told.Get());
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	const auto State = [Enemy]() { return BodyOf(*Enemy)->GetState(); };
	const float Cooldown = Enemy->GetAbilities()->Find(Type.Ability)->Cooldown;
	const auto Use = [&F, &Type, Enemy, Target]()
	{
		Enemy->GetAbilities()->Use(Type.Ability, Target);
		F.Tick(0.1f);
	};
	F.Tick(0.1f);
	Test.TestEqual(TEXT("Calm"), State(), EState::Calm);
	Test.TestTrue(TEXT("Just appeared: told at once, without a transition"), Told->Instants == TArray<bool>({true}));

	Use();
	Test.TestEqual(TEXT("Uses its ability"), State(), EState::Ability);
	F.Tick(Type.UseTime(*Enemy));
	Test.TestEqual(TEXT("Done"), State(), EState::AbilityDone);
	F.Tick(Cooldown);
	Use();
	Enemy->StopAttack();
	F.Tick(0.1f);
	Test.TestEqual(TEXT("Broken"), State(), EState::AbilityBroken);
	F.Tick(Cooldown);
	Use();
	EnemiesTest::Hit(Enemy, 0.4f * Enemy->GetHealth()->GetMaxHealth());
	F.Tick(0.1f);
	Test.TestEqual(TEXT("Staggered out of it"), State(), EState::Stagger);
	F.Tick(Enemy->GetStagger()->Settings.Duration + 0.1f);
	Test.TestEqual(TEXT("Then calm: the break is not shown late"), State(), EState::Calm);
	EnemiesTest::Hit(Enemy, 10000.f);
	F.Tick(0.05f);
	Test.TestEqual(TEXT("Dead"), State(), EState::Death);

	Test.TestTrue(TEXT("Told every change once"), Told->States == TArray<EState>({EState::Calm, EState::Ability, EState::AbilityDone,
		EState::Ability, EState::AbilityBroken, EState::Ability, EState::Stagger, EState::Calm, EState::Death}));
	Test.TestEqual(TEXT("Only the first one instant"), Told->Instants.FindLast(true), 0);
	return true;
}

bool EnemyBodyStateScenarios::TestHits(FAutomationTestBase& Test, const FType& Type)
{
	using namespace EnemyBodyStateScenariosPrivate;
	if (!HasBody(Test, Type))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	const TStrongObjectPtr<UEnemyBodyStateListener> Told(NewObject<UEnemyBodyStateListener>());
	AEnemyCharacter* Enemy = Spawn(*F.World, Type, FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.0, 0.0, 100.0)), Told.Get());
	F.Tick(1.f / 60.f, 1.f / 60.f);
	Enemy->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	EnemiesTest::Hit(Enemy, 5.f); // damage without a hit: a floor zone, a hack
	Test.TestEqual(TEXT("Damage from nowhere tells nothing"), Told->Hits.Num(), 0);
	Shoot(*Enemy, FVector::ForwardVector, 5.f); // it looks along Y: the shot flies to its left
	if (Test.TestEqual(TEXT("One hit told"), Told->Hits.Num(), 1))
	{
		Test.TestTrue(FString::Printf(TEXT("... to its left (%s)"), *Told->Hits[0].ToString()), Told->Hits[0].Equals(FVector::LeftVector, 0.01));
		Test.TestEqual(TEXT("... with its damage"), Told->Damages[0], 5.f);
	}
	return true;
}

bool EnemyBodyStateScenarios::TestReplicates(FAutomationTestBase& Test, const FType& Type)
{
	using namespace EnemyBodyStateScenariosPrivate;
	if (!HasBody(Test, Type))
	{
		return false;
	}
	const TSharedRef<FNetState> State = MakeShared<FNetState>();
	State->Type = Type;
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(Test, State, TEXT("A listen server with a client"), 30.0, []() { return FNetState::ClientPlayer() != nullptr; });
	WaitUntil(Test, State, TEXT("An enemy near the client's player"), 1.0, [State]() { return State->SpawnNearClient(); });
	WaitUntil(Test, State, TEXT("The client has its copy"), 10.0, [State]() { return State->ListenOnClient(); });
	WaitUntil(Test, State, TEXT("It uses its ability"), 5.0, [State]() { return State->Use(); });
	WaitUntil(Test, State, TEXT("The client is told of the ability"), 5.0, [State]()
	{
		return State->Client->States.Contains(EState::Ability);
	});
	WaitUntil(Test, State, TEXT("A heavy shot"), 1.0, [State]()
	{
		Shoot(*State->Enemy, FVector::ForwardVector, 0.4f * State->Enemy->GetHealth()->GetMaxHealth());
		return true;
	});
	WaitUntil(Test, State, TEXT("The client is told of the hit, to its left, and of the stagger"), 5.0, [State]()
	{
		return State->Client->Hits.ContainsByPredicate([](const FVector& Hit) { return Hit.Equals(FVector::LeftVector, 0.05); })
			&& State->Client->States.Contains(EState::Stagger);
	});
	WaitUntil(Test, State, TEXT("... and of the death"), 5.0, [State]()
	{
		EnemiesTest::Hit(State->Enemy.Get(), State->Enemy->IsDead() ? 0.f : 10000.f);
		return State->Client->States.Contains(EState::Death);
	});
	EndPlay(State);
	return true;
}

#endif
