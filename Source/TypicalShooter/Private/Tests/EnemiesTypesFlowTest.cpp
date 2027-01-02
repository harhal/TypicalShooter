// The enemy types over the network (enemy tactics R21, R22) in Play In Editor on Lvl_TestSandbox as a listen server with
// a client. The level's wave spawner fields every type after its shooter waves. The five type blueprints (and a BP_Enemy)
// are spawned around the client's player with their AI: each type attacks it its own way, and the client sees every
// sign - the scavenger's (the player keeps shooting at it) and the drone's wind-up, the caster's mark, the buffer's link, the summoner's
// ritual - on its copies, which wear their grey box looks; the drone's copy shows its active mode (open wings).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "Enemies/Types/EnemyScavenger.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"

namespace EnemiesTypesFlowTest
{
	struct FExpected
	{
		const TCHAR* Name;
		EEnemyTelegraphKind Kind;
	};

	const FExpected Expected[] = {
		{EnemyTypesTestContent::Scavenger, EEnemyTelegraphKind::WindUp},
		{EnemyTypesTestContent::ImpDrone, EEnemyTelegraphKind::WindUp},
		{EnemyTypesTestContent::Caster, EEnemyTelegraphKind::Mark},
		{EnemyTypesTestContent::Buffer, EEnemyTelegraphKind::Link},
		{EnemyTypesTestContent::Summoner, EEnemyTelegraphKind::Ritual},
	};

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> Server;
		TWeakObjectPtr<APawn> ClientPlayer; // the server's copy of the client's pawn
		TArray<TWeakObjectPtr<AEnemyCharacter>> Enemies;
		/** Class name -> sign kinds the client saw on that class's copies. */
		TMap<FString, TSet<EEnemyTelegraphKind>> SeenOnClient;
		bool bClientSawOpenWings = false;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		bool TryResolve()
		{
			Server = NetPIETest::FindWorld(NM_ListenServer);
			if (!Server.IsValid() || !Client())
			{
				return false;
			}
			for (FConstPlayerControllerIterator It = Server->GetPlayerControllerIterator(); It; ++It)
			{
				const APlayerController* Controller = It->Get();
				if (Controller && !Controller->IsLocalController())
				{
					ClientPlayer = Controller->GetPawn();
				}
			}
			const APlayerController* Local = Client()->GetFirstPlayerController();
			return ClientPlayer.IsValid() && Local && Local->GetPawn();
		}

		bool LevelFieldsEveryType() const
		{
			for (TActorIterator<AEnemyWaveSpawner> It(Server.Get()); It; ++It)
			{
				TSet<UClass*> Classes;
				for (const FEnemyWave& Wave : It->Waves)
				{
					for (const FEnemyWaveEntry& Entry : Wave.Enemies)
					{
						Classes.Add(Entry.EnemyClass.Get());
					}
				}
				bool bAll = true;
				for (const TCHAR* Name : EnemyTypesTestContent::GetTypeNames())
				{
					bAll &= Classes.Contains(EnemyTypesTestContent::LoadTypeClass(Name));
				}
				if (bAll)
				{
					return true;
				}
			}
			return false;
		}

		/** The types and a BP_Enemy on a half ring 900 cm in front of the client's player, with their AI. */
		bool SpawnTypes()
		{
			TArray<UClass*> Classes = {LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath)};
			for (const FExpected& Entry : Expected)
			{
				Classes.Add(EnemyTypesTestContent::LoadTypeClass(Entry.Name));
			}
			const FVector Forward = ClientPlayer->GetActorForwardVector().GetSafeNormal2D();
			for (int32 Index = 0; Index < Classes.Num(); ++Index)
			{
				if (!Classes[Index])
				{
					return false;
				}
				const float Angle = FMath::Lerp(-70.f, 70.f, float(Index) / (Classes.Num() - 1));
				const FVector Location = ClientPlayer->GetActorLocation() + Forward.RotateAngleAxis(Angle, FVector::UpVector) * 900.0
					+ FVector(0.0, 0.0, 30.0);
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				Enemies.Add(Server->SpawnActor<AEnemyCharacter>(Classes[Index], Location, (-Forward).Rotation(), Params));
			}
			return true;
		}

		/**
		 * Every frame: the player's shots at the scavenger. It leaves players alone without a reason, and one shot is a reason for
		 * GrudgeTime only, while the way up to the player and the wait for an attack token may take longer.
		 */
		void KeepScavengerAngry() const
		{
			for (const TWeakObjectPtr<AEnemyCharacter>& Enemy : Enemies)
			{
				const AEnemyScavenger* Robot = Cast<AEnemyScavenger>(Enemy.Get());
				if (Robot && ClientPlayer.IsValid())
				{
					Robot->GetAlert()->Provoke(*ClientPlayer);
				}
			}
		}

		/** Every frame: the signs the client's copies show, and the drone copy's wings. */
		void WatchClient()
		{
			for (TActorIterator<AEnemyCharacter> It(Client()); It; ++It)
			{
				const UEnemyTelegraphComponent* Telegraph = It->FindComponentByClass<UEnemyTelegraphComponent>();
				if (Telegraph && Telegraph->IsTelegraphing())
				{
					SeenOnClient.FindOrAdd(It->GetClass()->GetName()).Add(Telegraph->GetKind());
				}
				const AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(*It);
				bClientSawOpenWings |= Drone && Drone->GetMode() != EImpDroneMode::Stealth && Drone->GetLook()->IsGroupVisible(Drone->OpenWingsGroup)
					&& !Drone->GetLook()->IsGroupVisible(Drone->FoldedWingsGroup);
			}
		}

		bool ClientCopiesWearLooks() const
		{
			int32 Built = 0;
			for (TActorIterator<AEnemyCharacter> It(Client()); It; ++It)
			{
				Built += It->GetLook() && !It->GetLook()->GetPartMeshes().IsEmpty() ? 1 : 0;
			}
			return Built >= UE_ARRAY_COUNT(Expected) + 1;
		}

		FString Missing() const
		{
			TArray<FString> Names;
			for (const FExpected& Entry : Expected)
			{
				const TSet<EEnemyTelegraphKind>* Seen = SeenOnClient.Find(FString::Printf(TEXT("BP_Enemy_%s_C"), Entry.Name));
				if (!Seen || !Seen->Contains(Entry.Kind))
				{
					Names.Add(Entry.Name);
				}
			}
			return FString::Join(Names, TEXT(", "));
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout,
		TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			if (State->bFailed)
			{
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			if (Condition())
			{
				Test->AddInfo(FString::Printf(TEXT("%s (%.1f s)"), *What, Now - State->StepStarted));
				State->StepStarted = 0.0;
				return true;
			}
			if (Now - State->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (no sign on the client yet: %s)"), Timeout, *What, *State->Missing()));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesFlowTest, "TypicalShooter.Enemies.Types.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnemiesTypesFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("PIE runs as a listen server, the client's player is in"), 30.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The level's wave spawner fields every type"), 1.0, [State]() { return State->LevelFieldsEveryType(); });
	WaitUntil(this, State, TEXT("The types and a BP_Enemy face the client's player"), 1.0, [State]() { return State->SpawnTypes(); });
	WaitUntil(this, State, TEXT("The client's copies wear their looks"), 10.0, [State]() { return State->ClientCopiesWearLooks(); });
	WaitUntil(this, State, TEXT("The client sees every type's sign and the drone's open wings"), 60.0, [State]()
	{
		State->KeepScavengerAngry();
		State->WatchClient();
		return State->Missing().IsEmpty() && State->bClientSawOpenWings;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		for (const TWeakObjectPtr<AEnemyCharacter>& Enemy : State->Enemies)
		{
			if (Enemy.IsValid())
			{
				Enemy->Destroy();
			}
		}
		return true;
	}));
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
