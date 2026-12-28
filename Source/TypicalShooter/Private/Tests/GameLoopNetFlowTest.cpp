// The game loop over the network (GameLoop iteration 13), PIE as a listen server with one client: both start in the
// lobby, the run lift waits for both and takes both to the run's first level, the client leaves the shift (its request
// goes to the server) and spectates the host, the host leaves too, both see the extended contract terms and both are back in the
// lobby. Restores the editor play settings at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/GameLoopRules.h"
#include "GameLoop/LobbyRunLift.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/PauseMenuComponent.h"
#include "GameLoop/SurrenderComponent.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/NetPIETestSettings.h"
#include "Story/StorySettings.h"
#include "Tests/StoryTestFixture.h"
#include "Tests/TestMaps.h"

namespace GameLoopNetFlowTest
{

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }
		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		/** The server's controllers: the host's (local) one and the client's (remote) one. */
		static APlayerController* ServerController(const bool bHost)
		{
			UWorld* World = Server();
			if (!World)
			{
				return nullptr;
			}
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && It->Get()->IsLocalController() == bHost)
				{
					return It->Get();
				}
			}
			return nullptr;
		}

		static APlayerController* ClientController()
		{
			UWorld* World = Client();
			return World ? World->GetFirstPlayerController() : nullptr;
		}

		static bool HasPawns()
		{
			const APlayerController* Host = ServerController(true);
			const APlayerController* Remote = ServerController(false);
			const APlayerController* Local = ClientController();
			return Host && Host->GetPawn() && Remote && Remote->GetPawn() && Local && Local->GetPawn();
		}

		static bool BothInLobby()
		{
			return Server() && Client() && GameLoopRules::IsLobby(Server()) && GameLoopRules::IsLobby(Client()) && HasPawns();
		}

		static bool HasBuiltRun(UWorld* World)
		{
			for (TActorIterator<ALevelRoomsBuilder> It(World); World && It; ++It)
			{
				return It->GetPieces().Num() > 0;
			}
			return false;
		}

		static bool BothInRun()
		{
			UWorld* ServerWorld = Server();
			UWorld* ClientWorld = Client();
			return ServerWorld && ClientWorld && !GameLoopRules::IsLobby(ServerWorld) && !GameLoopRules::IsLobby(ClientWorld)
				&& HasBuiltRun(ServerWorld) && HasBuiltRun(ClientWorld) && HasPawns();
		}

		/** The client has every door of the server, its frame in the theme's colours (TileActor R16, R17). */
		static bool ClientSeesDoorFrames()
		{
			auto CountDoors = [](UWorld* World)
			{
				int32 Doors = 0;
				for (TActorIterator<ALevelDoor> It(World); It; ++It)
				{
					TInlineComponentArray<UStaticMeshComponent*> Meshes;
					It->GetComponents(Meshes);
					Meshes.RemoveAll([&It](const UStaticMeshComponent* Mesh) { return !Mesh->IsAttachedTo(It->GetThemedPart()); });
					Doors += Meshes.ContainsByPredicate([](const UStaticMeshComponent* Mesh) { return Mesh->GetMaterial(0) && Mesh->GetMaterial(0)->IsA<UMaterialInstanceDynamic>(); }) ? 1 : 0;
				}
				return Doors;
			};
			const int32 Doors = CountDoors(Server());
			return Doors > 0 && CountDoors(Client()) == Doors;
		}

		static bool IntoLift()
		{
			ALobbyRunLift* Lift = nullptr;
			for (TActorIterator<ALobbyRunLift> It(Server()); It; ++It)
			{
				Lift = *It;
			}
			APawn* Host = ServerController(true)->GetPawn();
			APawn* Remote = ServerController(false)->GetPawn();
			return Lift && Host->TeleportTo(Lift->GetActorLocation(), Host->GetActorRotation())
				&& Remote->TeleportTo(Lift->GetActorLocation() + FVector(80.f, 0.f, 0.f), Remote->GetActorRotation());
		}

		static bool IsDead(const APlayerController* Controller)
		{
			const UPlayerLifeComponent* Life = Controller ? UPlayerLifeComponent::Find(Controller->GetPawn()) : nullptr;
			return Life && Life->IsDead();
		}

		/** The controller clocks out through its own pause menu (a client's request goes to the server). */
		static bool Surrender(APlayerController* Controller)
		{
			const USurrenderComponent* Surrender = USurrenderComponent::Find(Controller);
			UPauseMenuComponent* Menu = UPauseMenuComponent::Find(Controller);
			if (!Surrender || !Menu || !Surrender->CanSurrender())
			{
				return false;
			}
			Menu->Open();
			Menu->ActivateItem(EPauseMenuItem::ClockOut);
			Menu->Confirm();
			return true;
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
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopNetFlowTest, "TypicalShooter.GameLoop.NetFlow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGameLoopNetFlowTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopNetFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	// The story has begun: no comic in the lobby.
	StoryTest::UseSave({GetDefault<UStorySettings>()->LobbyEvent});
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TestMaps::Lobby));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("Host and client start in the lobby"), 30.0, []() { return FState::BothInLobby(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("Both step into the run lift"), 1.0, []() { return FState::IntoLift(); });
	WaitUntil(this, State, TEXT("The lift takes both to the run's first level"), 40.0, []() { return FState::BothInRun(); });
	WaitUntil(this, State, TEXT("The client sees every door with its frame"), 5.0, []() { return FState::ClientSeesDoorFrames(); });

	WaitUntil(this, State, TEXT("The client knows it is in a run and leaves the shift"), 5.0, []()
	{
		return FState::Surrender(FState::ClientController());
	});
	WaitUntil(this, State, TEXT("The server: the client is down, the run goes on"), 5.0, []()
	{
		const URunSession* Session = FState::Server()->GetSubsystem<URunSession>();
		return FState::IsDead(FState::ServerController(false)) && Session && Session->GetOutcome() == ERunOutcome::None;
	});
	WaitUntil(this, State, TEXT("The client spectates the host"), 5.0, []()
	{
		const APlayerController* Remote = FState::ServerController(false);
		const APlayerController* Host = FState::ServerController(true);
		return Remote && Host && Host->GetPawn() && Remote->GetViewTarget() == Host->GetPawn();
	});
	WaitUntil(this, State, TEXT("The host leaves the shift too: the run is lost"), 5.0, []()
	{
		FState::Surrender(FState::ServerController(true));
		const URunSession* Session = FState::Server()->GetSubsystem<URunSession>();
		return Session && Session->GetOutcome() == ERunOutcome::Lost;
	});
	WaitUntil(this, State, TEXT("The client shows the extended contract terms"), 5.0, []()
	{
		const URunOutcomeNoticeComponent* Notice = URunOutcomeNoticeComponent::Find(FState::ClientController());
		return Notice && Notice->GetOutcome() == ERunOutcome::Lost && Notice->IsScreenShown();
	});
	WaitUntil(this, State, TEXT("Both are back in the lobby"), 40.0, []() { return FState::BothInLobby(); });

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([]() { StoryTest::RestoreSave(); return true; }));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
