// End-to-end check of layered levels in Play In Editor on Lvl_Rooms (LevelRooms, iteration 15): the level is built with
// floors the player stands on, the player starts in the entrance elevator, the main exit elevator is open and E there
// rebuilds the level. In a rendering editor it saves Saved/Screenshots/WindowsEditor/LevelRoomsFlow_Entrance.png and
// LevelRoomsFlow_Corridor.png (a wall niche in a corridor chamfer, LevelStructures R1a).
// Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "UnrealClient.h"

namespace LevelRoomsFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/LevelGen/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		int32 FirstSeed = 0;
		double StepStarted = 0.0;
		double StandingSince = 0.0;
		bool bFailed = false;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			PIETestWorld::RemoveOtherPlayerPawns(*World);
			Controller = World->GetFirstPlayerController();
			Player = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			for (TActorIterator<ALevelRoomsBuilder> It(World.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Player.IsValid() && Builder.IsValid() && Builder->GetPieces().Num() > 0 && Builder->GetExits().Num() > 0;
		}

		bool PlayerInEntrance() const
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			return Builder->GetGeometry().FindCell(Player->GetActorLocation()) == Layout.GetElevatorCell(Layout.Entrance);
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (ViewportClient)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}

		/** The player looks out through the entrance elevator's door. */
		bool LookOutOfEntrance() const
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			const TArray<int32> Doors = Layout.GetDoorsOf(Layout.Entrance);
			if (Doors.IsEmpty())
			{
				return false;
			}
			const FLevelDoor& Door = Layout.Doors[Doors[0]];
			const FLevelCell Cell = Layout.GetElevatorCell(Layout.Entrance);
			const ELevelCellDir Out = Door.Cell == Cell ? Door.Dir : LevelCells::Opposite(Door.Dir);
			Controller->SetControlRotation(FRotator(-5.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Out)), 0.f));
			return true;
		}

		/** The player in a corridor, 3 m in front of a wall niche, looking at it. */
		bool StandBeforeNiche() const
		{
			for (const AActor* Piece : Builder->GetPieces())
			{
				if (const ALevelGreyNiche* Niche = Cast<ALevelGreyNiche>(Piece))
				{
					const FRotator Facing(0.f, Niche->GetActorRotation().Yaw + 180.f, 0.f);
					const FVector Spot = Niche->GetActorLocation() - Facing.Vector() * 300.f + FVector(0.f, 0.f, 100.f);
					Controller->SetControlRotation(FRotator(-8.f, Facing.Yaw + 20.f, 0.f));
					return Player->TeleportTo(Spot, Facing);
				}
			}
			return false;
		}

		/** The player in front of the main exit (inner side), looking at it. */
		bool StandBeforeExit() const
		{
			const ALevelExit* Exit = Builder->GetExits()[0];
			const FRotator Facing(0.f, Exit->GetActorRotation().Yaw, 0.f);
			const FVector Spot = Exit->GetActorLocation() - Facing.Vector() * 250.f + FVector(0.f, 0.f, 100.f);
			Controller->SetControlRotation(FRotator(0.f, Facing.Yaw, 0.f));
			return Player->TeleportTo(Spot, Facing);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsFlowTest, "TypicalShooter.LevelRooms.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLevelRoomsFlowTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the level: player, builder, pieces, exits"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The level has arenas and doors"), 1.0, [State]()
	{
		State->FirstSeed = State->Builder->GetLayout().Seed;
		return State->Builder->GetArenas().Num() > 0 && State->Builder->GetDoors().Num() > 0;
	});
	// The level starts with a simulated ride in the entrance cab (LevelGenerationRules A4b): the scrolling shaft.
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("LevelRoomsFlow_Ride"), true, false);
		}
	}, 0.5f));
	WaitUntil(this, State, TEXT("The player stands in the entrance elevator for 2 s (the floor holds)"), 10.0, [State]()
	{
		const double Now = FPlatformTime::Seconds();
		const bool bStanding = State->PlayerInEntrance() && FMath::Abs(State->Player->GetVelocity().Z) < 1.0;
		State->StandingSince = bStanding ? (State->StandingSince == 0.0 ? Now : State->StandingSince) : 0.0;
		return bStanding && Now - State->StandingSince > 2.0;
	});
	WaitUntil(this, State, TEXT("The player looks out of the elevator"), 1.0, [State]() { return State->LookOutOfEntrance(); });
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("LevelRoomsFlow_Entrance"), true, false);
		}
	}, 0.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("The player stands in a corridor before a wall niche"), 1.0, [State]() { return State->StandBeforeNiche(); });
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("LevelRoomsFlow_Corridor"), true, false);
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.8f));
	WaitUntil(this, State, TEXT("The main exit is open"), 1.0, [State]() { return State->Builder->GetExits()[0]->IsOpen(); });
	WaitUntil(this, State, TEXT("The player stands before the main exit"), 1.0, [State]() { return State->StandBeforeExit(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("E at the open exit"), 1.0, [State]()
	{
		State->SendKey(EKeys::E, IE_Pressed);
		State->SendKey(EKeys::E, IE_Released);
		return true;
	});
	WaitUntil(this, State, TEXT("The level is rebuilt: level 1, a new seed"), 5.0, [State]()
	{
		return State->Builder->GetLevelNumber() == 1 && State->Builder->GetLayout().Seed != State->FirstSeed;
	});
	WaitUntil(this, State, TEXT("The same pawn stands in the new entrance"), 5.0, [State]()
	{
		return State->Controller->GetPawn() == State->Player.Get() && State->PlayerInEntrance();
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
