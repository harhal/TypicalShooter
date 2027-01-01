// A worker under a tie parasite over the network (TieParasite, "Сеть"), PIE as a listen server with one client on Lvl_TestSandbox: the client sees
// them walk, the tie strike, the parasite knocked off, its death and the sign in place of the worker. Restores the editor play settings.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/TieParasiteAnimInstance.h"
#include "EngineUtils.h"
#include "OfficeWorkers/LaidOffSign.h"
#include "OfficeWorkers/OfficeWorkerAnimInstance.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/TestMaps.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteNetFlowTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemyTieParasite> Parasite;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }

		template <class T>
		static T* OnClient()
		{
			UWorld* World = NetPIETest::FindWorld(NM_Client);
			if (!World)
			{
				return nullptr;
			}
			const TActorIterator<T> It(World);
			return It ? *It : nullptr;
		}

		static bool HasPawns()
		{
			UWorld* World = Server();
			if (!World)
			{
				return false;
			}
			int32 Pawns = 0;
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				Pawns += It->Get() && It->Get()->GetPawn() ? 1 : 0;
			}
			const UWorld* Client = NetPIETest::FindWorld(NM_Client);
			return Pawns == 2 && Client && Client->GetFirstPlayerController() && Client->GetFirstPlayerController()->GetPawn();
		}

		/** Out of the sting's reach of the host, as a summoner brings it. */
		bool Summon()
		{
			const APawn* Player = Server()->GetFirstPlayerController()->GetPawn();
			const FTransform Place(Player->GetActorLocation() + 1200.0 * Player->GetActorForwardVector());
			UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker"));
			Parasite = Server()->SpawnActorDeferred<AEnemyTieParasite>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Parasite->FinishSpawning(Place);
			Parasite->ArriveSummoned();
			return Parasite->GetHost() != nullptr;
		}

		static const UTieParasiteAnimInstance* ClientBody()
		{
			const AEnemyTieParasite* Seen = OnClient<AEnemyTieParasite>();
			return Seen ? Cast<UTieParasiteAnimInstance>(Seen->GetMesh()->GetAnimInstance()) : nullptr;
		}

		static bool ClientSees(const ETieParasiteBodyState State)
		{
			const UTieParasiteAnimInstance* Body = ClientBody();
			return Body && Body->GetBodyState() == State;
		}

		static bool ClientSeesWalk()
		{
			const AOfficeWorker* Worker = OnClient<AOfficeWorker>();
			const UOfficeWorkerAnimInstance* Walk = Worker ? Cast<UOfficeWorkerAnimInstance>(Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetAnimInstance()) : nullptr;
			return Walk && Walk->IsWalking() && OnClient<AEnemyTieParasite>()->GetHost() == Worker;
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = State->bFailed || Condition();
			if (!bDone && Now - State->StepStarted <= Timeout)
			{
				return false;
			}
			if (!bDone)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
			}
			State->StepStarted = 0.0;
			return true;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteNetFlowTest, "TypicalShooter.TieParasite.NetFlow", ShootingTest::Flags)
bool FTieParasiteNetFlowTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteNetFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	AEnemyWaveSpawner::SetWavesEnabled(false);
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("Both players are there"), 30.0, [] { return FState::HasPawns(); });
	WaitUntil(this, State, TEXT("It comes on a worker"), 1.0, [State] { return State->Summon(); });
	WaitUntil(this, State, TEXT("The client sees it on the neck"), 5.0, [] { return FState::ClientSees(ETieParasiteBodyState::OnNeck); });
	WaitUntil(this, State, TEXT("The client sees the worker under it walk"), 10.0, [] { return FState::ClientSeesWalk(); });
	WaitUntil(this, State, TEXT("The client sees the tie strike"), 20.0, []
	{
		const UTieParasiteAnimInstance* Body = FState::ClientBody();
		return Body && Body->GetStrikeWeight() > 0.9f && Body->GetStrikeStretch() > 0.5f;
	});
	WaitUntil(this, State, TEXT("The client sees the sign in place of the worker"), 40.0, [] { return FState::OnClient<ALaidOffSign>() && !FState::OnClient<AOfficeWorker>(); });
	WaitUntil(this, State, TEXT("The client sees the parasite stunned"), 3.0, [] { return FState::ClientSees(ETieParasiteBodyState::Stunned); });
	WaitUntil(this, State, TEXT("It is shot"), 1.0, [State] { EnemiesTest::Hit(State->Parasite.Get(), 100000.f); return State->Parasite->IsDead(); });
	WaitUntil(this, State, TEXT("The client sees it die"), 3.0, [] { return FState::ClientSees(ETieParasiteBodyState::Dead); });

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		AEnemyWaveSpawner::SetWavesEnabled(true);
		return true;
	}));
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
