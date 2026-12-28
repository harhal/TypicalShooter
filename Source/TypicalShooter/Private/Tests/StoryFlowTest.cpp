// End-to-end check of the story in Play In Editor (ChapterEnding R5-R11, R15): the first visit to the lobby shows how the
// story begins, the run's last level has one lift, leaving on it saves the chapter's event and shows its comic, skipping it
// brings the player to the lobby, the next run is in the next chapter. The run asset is cut to one level in memory for the
// test. In a rendering editor: Saved/Screenshots/WindowsEditor/StoryFlow_Start.png, StoryFlow_Ending.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/GameLoopRules.h"
#include "GameLoop/LobbyRunLift.h"
#include "GameLoop/RunSession.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Story/StorySettings.h"
#include "Tests/LevelParamsTestDefaults.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/RunContentTestFixture.h"
#include "Tests/StoryTestFixture.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterPlayerController.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

namespace StoryFlowTest
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TArray<FRunLevel> RunLevels;
		double StepStarted = 0.0;
		int32 Polls = 0;
		bool bFailed = false;

		bool Resolve()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			PIETestWorld::RemoveOtherPlayerPawns(*World);
			Controller = Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController());
			Player = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			return Player.IsValid() && Player->HasActorBegunPlay();
		}

		bool InLobby() { return Resolve() && GameLoopRules::IsLobby(World.Get()); }

		bool InRun()
		{
			if (!Resolve() || GameLoopRules::IsLobby(World.Get()))
			{
				return false;
			}
			for (TActorIterator<ALevelRoomsBuilder> It(World.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		UComicScreenComponent* Comic() const { return UComicScreenComponent::Find(Controller.Get()); }

		bool Reads(const FGameplayTag Event) const
		{
			return Comic() && Comic()->IsOpen() && Comic()->GetComic()->Event == Event;
		}

		bool Happened(const FGameplayTag Event) const
		{
			const UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(World.Get());
			return Progress && Progress->GetStoryEvents().HasTagExact(Event);
		}

		/** A tap now and then: a key pressed on every frame counts as held. */
		void Press(const FKey& Key)
		{
			if (++Polls % 10 != 0)
			{
				return;
			}
			UGameViewportClient* Viewport = World->GetGameViewport();
			for (const EInputEvent Event : {IE_Pressed, IE_Released})
			{
				Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), Key, Event,
					FPlatformTime::Cycles64()));
			}
		}

		/** The other PIE clients of a listen server session do not keep the test waiting. */
		void SkipOthersComics() const
		{
			for (TObjectIterator<UComicScreenComponent> It; It; ++It)
			{
				if (It->IsOpen() && *It != Comic())
				{
					It->Skip();
				}
			}
		}

		bool StepIntoRunLift() const
		{
			const TActorIterator<ALobbyRunLift> Lift(World.Get());
			return Lift && Player->TeleportTo(Lift->GetActorLocation(), Player->GetActorRotation());
		}

		bool EnterBossArena() const
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			return Layout.Blocks[Layout.BossArena].Cells.ContainsByPredicate([this](const FLevelCell& Cell)
			{
				return Player->TeleportTo(Builder->GetGeometry().GetCellLocation(Cell) + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
			});
		}

		/** The arena's only enemy, of the chapter's class, is dead. */
		bool BeatBoss() const
		{
			const UStoryChapter* Chapter = URunSession::Get(World.Get())->GetChapter();
			for (TActorIterator<AEnemyCharacter> It(World.Get()); It; ++It)
			{
				const bool bBoss = Chapter && It->GetClass() == Chapter->BossClass.Get();
				It->Destroy();
				return bBoss;
			}
			return false;
		}

		bool StandInExitLift() const
		{
			const ALevelExit* Exit = Builder->GetExits()[0];
			const FRotator Facing(0.f, Exit->GetActorRotation().Yaw, 0.f);
			return Player->TeleportTo(Exit->GetActorLocation() - Facing.Vector() * 250.f + FVector(0.f, 0.f, 100.f), Facing);
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			if (State->bFailed)
			{
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = Condition();
			if (!bDone && Now - State->StepStarted <= Timeout)
			{
				return false;
			}
			if (!bDone)
			{
				const UComicScreenComponent* Comic = State->Comic();
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (comic page %d)"), Timeout, *What, Comic && Comic->IsOpen() ? Comic->GetReading().Page : INDEX_NONE));
				State->bFailed = true;
			}
			State->StepStarted = 0.0;
			return true;
		}));
	}

	void Screenshot(const TSharedRef<FState>& State, const TCHAR* Name)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Name]()
		{
			if (!State->bFailed && FApp::CanEverRender())
			{
				FScreenshotRequest::RequestScreenshot(Name, true, false);
			}
		}, 0.5f));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	}

	void AddStart(FAutomationTestBase* Test, const TSharedRef<FState>& State)
	{
		const FGameplayTag Start = GetDefault<UStorySettings>()->LobbyEvent;
		WaitUntil(Test, State, TEXT("The first visit to the lobby: how the story begins"), 20.0, [State, Start]() { return State->InLobby() && State->Reads(Start); });
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
		Screenshot(State, TEXT("StoryFlow_Start"));
		WaitUntil(Test, State, TEXT("The player stands still, the HUD hides"), 1.0, [State]()
		{
			return State->Controller->IsMoveInputIgnored() && State->Controller->IsLookInputIgnored() && State->Controller->IsScreenOpen();
		});
		WaitUntil(Test, State, TEXT("Enter pages through it to the lobby"), 5.0, [State]()
		{
			State->Press(EKeys::Enter);
			return !State->Comic()->IsOpen();
		});
		WaitUntil(Test, State, TEXT("The start is saved, the player walks"), 1.0, [State, Start]()
		{
			return State->Happened(Start) && !State->Controller->IsMoveInputIgnored() && !State->Controller->IsScreenOpen();
		});
	}

	void AddLastLevel(FAutomationTestBase* Test, const TSharedRef<FState>& State)
	{
		WaitUntil(Test, State, TEXT("The player steps into the run lift"), 1.0, [State]() { return State->StepIntoRunLift(); });
		WaitUntil(Test, State, TEXT("The run's last level"), 30.0, [State]() { return State->InRun(); });
		WaitUntil(Test, State, TEXT("It has one lift and the first chapter"), 1.0, [State]()
		{
			return State->Builder->GetExits().Num() == 1 && URunSession::Get(State->World.Get())->GetChapter() == State->Builder->Run->Chapters[0];
		});
		WaitUntil(Test, State, TEXT("The player is in the boss arena"), 1.0, [State]() { return State->EnterBossArena(); });
		WaitUntil(Test, State, TEXT("The chapter's boss comes and dies"), 10.0, [State]() { return State->BeatBoss(); });
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
		WaitUntil(Test, State, TEXT("With the key card the lift leaves"), 5.0, [State]()
		{
			LevelParamsTest::TakeKeyCard(*State->Builder);
			return State->StandInExitLift();
		});
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
		WaitUntil(Test, State, TEXT("The way up is used"), 1.0, [State]()
		{
			IPlayerInteractive::Execute_Interact(State->Builder->GetExits()[0], EInteractionType::Open);
			return true;
		});
	}

	void AddEnding(FAutomationTestBase* Test, const TSharedRef<FState>& State)
	{
		WaitUntil(Test, State, TEXT("The chapter's comic, its event saved already"), 20.0, [State]()
		{
			return State->Reads(StoryTest::FirstEvent()) && State->Happened(StoryTest::FirstEvent());
		});
		Screenshot(State, TEXT("StoryFlow_Ending"));
		WaitUntil(Test, State, TEXT("Right mouse skips it: back in the lobby"), 30.0, [State]()
		{
			if (State->Comic() && State->Comic()->IsOpen() && !State->Comic()->GetReading().bFinished)
			{
				State->Press(EKeys::RightMouseButton);
			}
			State->SkipOthersComics();
			return State->InLobby();
		});
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
		WaitUntil(Test, State, TEXT("The start is not shown again"), 1.0, [State]() { return State->Resolve() && State->Comic() && !State->Comic()->IsOpen(); });
		WaitUntil(Test, State, TEXT("The player steps into the run lift again"), 1.0, [State]() { return State->StepIntoRunLift(); });
		WaitUntil(Test, State, TEXT("The next run is in the second chapter"), 30.0, [State]()
		{
			return State->InRun() && URunSession::Get(State->World.Get())->GetChapter() == State->Builder->Run->Chapters[1];
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryFlowTest, "TypicalShooter.Story.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FStoryFlowTest::RunTest(const FString& Parameters)
{
	using namespace StoryFlowTest;
	URunDefinition* Run = const_cast<URunDefinition*>(RunContentTest::LoadRun());
	if (!TestNotNull(TEXT("DA_Run_Default"), Run) || !TestTrue(TEXT("Two chapters"), Run->Chapters.Num() > 1))
	{
		return false;
	}
	const TSharedRef<FState> State = MakeShared<FState>();
	State->RunLevels = Run->Levels;
	Run->Levels.SetNum(1);
	StoryTest::UseSave({});
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	TestMaps::StartPIE(TestMaps::Lobby);
	AddStart(this, State);
	AddLastLevel(this, State);
	AddEnding(this, State);
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, KeptRun = TStrongObjectPtr<URunDefinition>(Run)]()
	{
		KeptRun->Levels = State->RunLevels;
		StoryTest::RestoreSave();
		return true;
	}));
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
