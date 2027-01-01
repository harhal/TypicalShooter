// Push and stun over the network (push and stun R22, R18) on Lvl_TestSandbox with a listen server and a client: the client sees the
// bars, the stun and the outline of an enemy and the stun of the boss, draws the fade itself; who joins later sees the same. A pushed player
// of the client slides where the server moves them, without being thrown back, with a lag as on the internet.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "Engine/NetDriver.h"
#include "EngineUtils.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/PushTestHits.h"
#include "Tests/TestMaps.h"
#include "UI/CombatHud/BossStatusSubsystem.h"

namespace PushFlowTest
{
	/** Longer than a player needs to join. */
	constexpr float Lasting = 120.f;

	/** Of the push the player gets: as of the boss's ram. */
	constexpr float Strength = 1100.f;

	struct FFlow
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemyCharacter> Enemy;
		TWeakObjectPtr<AEnemyCharacter> Boss;
		/** The client's pushed player. */
		FVector PushedFrom = FVector::ZeroVector;
		double LastWay = 0.0;
		double WorstStepBack = 0.0;
		/** Further in a frame than the push could take them. */
		double WorstJump = 0.0;
		int32 Jumps = 0;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }

		/** The clients whose player has a body. */
		static TArray<UWorld*> Clients()
		{
			TArray<UWorld*> Found;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
				const APlayerController* Local = World && World->GetNetMode() == NM_Client ? World->GetFirstPlayerController() : nullptr;
				if (Local && Local->GetPawn())
				{
					Found.Add(World);
				}
			}
			return Found;
		}

		static APawn* ClientPlayer() { return Clients()[0]->GetFirstPlayerController()->GetPawn(); }

		/** The same player on the server. */
		static APawn* ServerPlayer()
		{
			for (TActorIterator<APlayerController> It(Server()); It; ++It)
			{
				if (!It->IsLocalController() && It->GetPawn())
				{
					return It->GetPawn();
				}
			}
			return nullptr;
		}

		/** Without AI, in front of the client's player; stunned for long once stunned. */
		static AEnemyCharacter* Spawn(UClass* Class, const FVector& Offset)
		{
			const APawn* Player = ServerPlayer();
			if (!Class || !Player)
			{
				return nullptr;
			}
			const double Lift = Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight();
			const FTransform Transform(Player->GetActorLocation() + Offset + FVector(0.0, 0.0, Lift + 5.0));
			AEnemyCharacter* Enemy = Server()->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
			Enemy->FinishSpawning(Transform);
			Enemy->GetPushable()->Settings.StunDuration = Lasting;
			return Enemy;
		}

		static const AEnemyCharacter* CopyIn(const UWorld* World, const UClass* Class)
		{
			for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
			{
				if (It->GetClass() == Class && It->HasActorBegunPlay())
				{
					return *It;
				}
			}
			return nullptr;
		}

		const FHudStun* StunIn(const UWorld* World) const
		{
			const AEnemyCharacter* Copy = CopyIn(World, Enemy->GetClass());
			return Copy ? &Copy->GetPushable()->GetHudStun() : nullptr;
		}

		static bool ShowsBars(const UWorld* World, const AActor* Copy)
		{
			const FHudEnemy* Found = World->GetSubsystem<UEnemyBarsSubsystem>()->GetHudEnemies().FindByPredicate([Copy](const FHudEnemy& Each) { return Each.Actor == Copy; });
			return Found && Found->Bars.GetOpacity(ServerClock::Now(World), EnemyBarsTest::Look()) > 0.f;
		}

		/** As much built up as on the server, by the client's own count. */
		bool SeesTheBuildup(const UWorld* World) const
		{
			const FHudStun* Stun = StunIn(World);
			const float OnServer = StunIn(Server())->GetBuildup(ServerClock::Now(Server()));
			return Stun && OnServer > 0.f && FMath::IsNearlyEqual(Stun->GetBuildup(ServerClock::Now(World)), OnServer, 0.15f) && ShowsBars(World, CopyIn(World, Enemy->GetClass()));
		}

		bool SeesTheStun(const UWorld* World) const
		{
			const FHudStun* Stun = StunIn(World);
			if (!Stun || !Stun->IsStunned(ServerClock::Now(World)))
			{
				return false;
			}
			const AEnemyCharacter* Copy = CopyIn(World, Enemy->GetClass());
			return ShowsBars(World, Copy) && Copy->GetMesh()->bRenderCustomDepth && Copy->GetMesh()->CustomDepthStencilValue == UCombatHudSettings::Get().StunnedStencil
				&& World->GetSubsystem<UBossStatusSubsystem>()->GetHudBoss().Stun.IsStunned(ServerClock::Now(World));
		}

		static void SetLag(const int32 Milliseconds)
		{
			FPacketSimulationSettings Lag;
			Lag.PktLag = Milliseconds;
			Server()->GetNetDriver()->SetPacketSimulationSettings(Lag);
			Clients()[0]->GetNetDriver()->SetPacketSimulationSettings(Lag);
		}

		void PushThePlayer()
		{
			PushedFrom = ClientPlayer()->GetActorLocation();
			FPush Push;
			Push.Direction = -FVector::ForwardVector;
			Push.Strength = Strength;
			Push.ApplyTo(*ServerPlayer());
		}

		/** Follows the client's player frame by frame. */
		void Watch()
		{
			const double Way = PushedFrom.X - ClientPlayer()->GetActorLocation().X;
			WorstStepBack = FMath::Max(WorstStepBack, LastWay - Way);
			const double Jump = Way - LastWay - Strength * Clients()[0]->GetDeltaSeconds();
			WorstJump = FMath::Max(WorstJump, Jump);
			Jumps += Jump > 20.0 ? 1 : 0;
			LastWay = Way;
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FFlow>& Flow, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, Flow, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			Flow->StepStarted = Flow->StepStarted == 0.0 ? Now : Flow->StepStarted;
			if (Flow->bFailed || Condition())
			{
				Flow->StepStarted = 0.0;
				return true;
			}
			if (Now - Flow->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				Flow->bFailed = true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushFlowTest, "TypicalShooter.Push.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPushFlowTest::RunTest(const FString& Parameters)
{
	using namespace PushFlowTest;
	const TSharedRef<FFlow> Flow = MakeShared<FFlow>();
	Flow->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, Flow, TEXT("A listen server with a client"), 30.0, []() { return FFlow::Server() && FFlow::Clients().Num() == 1 && FFlow::ServerPlayer(); });

	// The player first, on an empty field.
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	WaitUntil(this, Flow, TEXT("A lag of 100 ms there and back"), 1.0, []() { FFlow::SetLag(50); return true; });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	WaitUntil(this, Flow, TEXT("The client's player is pushed"), 1.0, [Flow]() { Flow->PushThePlayer(); return true; });
	const TSharedRef<double> Since = MakeShared<double>(0.0);
	WaitUntil(this, Flow, TEXT("They slide and stop"), 5.0, [Flow, Since]()
	{
		Flow->Watch();
		*Since = *Since == 0.0 ? FPlatformTime::Seconds() : *Since;
		return FPlatformTime::Seconds() - *Since > 1.5;
	});
	WaitUntil(this, Flow, TEXT("The way was smooth"), 1.0, [this, Flow]()
	{
		const double Apart = FVector::Dist2D(FFlow::ClientPlayer()->GetActorLocation(), FFlow::ServerPlayer()->GetActorLocation());
		AddInfo(FString::Printf(TEXT("Slid %.0f cm, jumped %d times, by %.1f at most, thrown back %.1f, apart from the server %.1f, a frame of %.3f s"), Flow->LastWay, Flow->Jumps, Flow->WorstJump, Flow->WorstStepBack, Apart,
			FFlow::Clients()[0]->GetDeltaSeconds()));
		TestTrue(TEXT("The client's player has moved"), Flow->LastWay > 150.0);
		// Two or three jumps catch up with the server, which has begun a lag earlier; without running the push itself the client jumps all the way.
		TestTrue(TEXT("... slides by themselves, not from correction to correction"), Flow->Jumps <= 4);
		TestTrue(TEXT("... was not thrown back on the way"), Flow->WorstStepBack < 10.0);
		TestTrue(TEXT("... and stands where the server has them"), Apart < 10.0);
		FFlow::SetLag(0);
		return true;
	});

	WaitUntil(this, Flow, TEXT("An enemy and a boss"), 1.0, [Flow]()
	{
		Flow->Enemy = FFlow::Spawn(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer), FVector(300.0, 0.0, 0.0));
		Flow->Boss = FFlow::Spawn(CentaurTest::LoadBossClass(), FVector(900.0, 0.0, 0.0));
		return Flow->Enemy.IsValid() && Flow->Boss.IsValid();
	});
	WaitUntil(this, Flow, TEXT("The client has them, without bars"), 10.0, [Flow]()
	{
		const UWorld* Client = FFlow::Clients()[0];
		const AEnemyCharacter* Copy = FFlow::CopyIn(Client, Flow->Enemy->GetClass());
		return Copy && FFlow::CopyIn(Client, Flow->Boss->GetClass()) && !FFlow::ShowsBars(Client, Copy);
	});
	WaitUntil(this, Flow, TEXT("Stun builds up"), 1.0, [Flow]() { PushTest::HitWithStun(*Flow->Enemy, 0.95f); return true; });
	WaitUntil(this, Flow, TEXT("The client sees as much"), 0.9, [Flow]() { return Flow->SeesTheBuildup(FFlow::Clients()[0]); });
	WaitUntil(this, Flow, TEXT("It fades on the client without another word"), 3.0, [Flow]()
	{
		const UWorld* Client = FFlow::Clients()[0];
		return Flow->StunIn(Client)->GetBuildup(ServerClock::Now(Client)) == 0.f && Flow->StunIn(Client)->Peak > 0.f;
	});
	WaitUntil(this, Flow, TEXT("Both are stunned"), 1.0, [Flow]() { return Flow->Enemy->GetPushable()->StunAtOnce() && Flow->Boss->GetPushable()->StunAtOnce(); });
	WaitUntil(this, Flow, TEXT("The client sees the stun, the outline, the boss's too"), 5.0, [Flow]() { return Flow->SeesTheStun(FFlow::Clients()[0]); });
	WaitUntil(this, Flow, TEXT("Another player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Flow, TEXT("They are in"), 40.0, []() { return FFlow::Clients().Num() == 2; });
	WaitUntil(this, Flow, TEXT("They see the same"), 10.0, [Flow]() { return Flow->SeesTheStun(FFlow::Clients()[0]) && Flow->SeesTheStun(FFlow::Clients()[1]); });
	WaitUntil(this, Flow, TEXT("It dies stunned"), 1.0, [Flow]()
	{
		Flow->Enemy->GetHealth()->Lose(2.f * Flow->Enemy->GetHealth()->GetMaxHealth());
		return Flow->Enemy->IsDead();
	});
	WaitUntil(this, Flow, TEXT("No bars and no outline are left for anybody"), 5.0, [Flow]()
	{
		return !FFlow::Clients().ContainsByPredicate([Flow](const UWorld* World)
		{
			const AEnemyCharacter* Copy = FFlow::CopyIn(World, Flow->Enemy->GetClass());
			return Copy && (Copy->GetMesh()->bRenderCustomDepth || FFlow::ShowsBars(World, Copy));
		});
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flow]() { Flow->Saved.Apply(); return true; }));
	return true;
}

#endif
