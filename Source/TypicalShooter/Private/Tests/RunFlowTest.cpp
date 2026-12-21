// End-to-end check of the run in Play In Editor on Lvl_Rooms (Run, iteration 15): the first level is the run's first
// level (number 1, level 1, its biome, loot and enemies at level 1); E at the main exit builds the run's second level
// (number 2, its level, one of its biomes, loot at its level); in an arena there the fight's enemies come at that level,
// with more health. In a rendering editor it saves Saved/Screenshots/WindowsEditor/RunFlow_Entrance.png,
// RunFlow_FirstArena.png (the first level's arena from above: the run's first biome) and RunFlow_Arena.png. Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/RunDefinition.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "UnrealClient.h"

namespace RunFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson");

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<ALevelArena> Arena;
		double StepStarted = 0.0;
		bool bFailed = false;
		/** The main exit's lift style on level 1 (RunBiomes R8). */
		TWeakObjectPtr<const ULevelRoomStyle> ExitLift;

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
			return Player.IsValid() && Builder.IsValid() && Builder->Run && Builder->GetPieces().Num() > 0 && Builder->GetExits().Num() > 0;
		}

		/** Biomes of the run level by 0-based index contain the builder's biome. */
		bool BiomeOfRunLevel(const int32 Index) const
		{
			const TArray<FRunLevel>& Levels = Builder->Run->Levels;
			return Levels.IsValidIndex(Index) && Levels[Index].Biomes.ContainsByPredicate([this](const FRunBiomeEntry& Entry)
			{
				return Entry.Biome == Builder->Biome;
			});
		}

		/** Every arena's loot and enemies at the built level's level. */
		bool ArenasAtLevel() const
		{
			const int32 Level = Builder->GetDifficultyLevel();
			return Builder->GetArenas().Num() > 0 && !Builder->GetArenas().ContainsByPredicate([Level](const ALevelArena* Arena)
			{
				return !IsValid(Arena) || Arena->LootLevel != Level || Arena->EnemyLevel != Level;
			});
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

		void SetFlying(const bool bFlying) const
		{
			const ACharacter* Character = Cast<ACharacter>(Player.Get());
			if (Character && Character->GetCharacterMovement())
			{
				Character->GetCharacterMovement()->SetMovementMode(bFlying ? MOVE_Flying : MOVE_Walking);
			}
		}

		FVector GetArenaCenter(const ALevelArena& Target) const
		{
			FVector Center = FVector::ZeroVector;
			for (const FLevelCell& Cell : Target.Cells)
			{
				Center += Builder->GetGeometry().GetCellLocation(Cell) / Target.Cells.Num();
			}
			return Center;
		}

		/** The player hovers over the first arena's first cell, looking down across it (outside it: no fight). */
		bool LookOverArena() const
		{
			const ALevelArena* Target = Builder->GetArenas()[0];
			const FVector Spot = Builder->GetGeometry().GetCellLocation(Target->Cells[0]) + FVector(0.f, 0.f, 1400.f);
			const FVector Across = GetArenaCenter(*Target) - Spot;
			const float Yaw = FVector(Across.X, Across.Y, 0.0).Size() > 100.0 ? Across.Rotation().Yaw : 0.f;
			SetFlying(true);
			Controller->SetControlRotation(FRotator(-40.f, Yaw, 0.f));
			return Player->TeleportTo(Spot, FRotator(0.f, Yaw, 0.f));
		}

		bool StandBeforeExit() const
		{
			SetFlying(false);
			const ALevelExit* Exit = Builder->GetExits()[0];
			const FRotator Facing(0.f, Exit->GetActorRotation().Yaw, 0.f);
			const FVector Spot = Exit->GetActorLocation() - Facing.Vector() * 250.f + FVector(0.f, 0.f, 100.f);
			Controller->SetControlRotation(FRotator(0.f, Facing.Yaw, 0.f));
			return Player->TeleportTo(Spot, Facing);
		}

		/** The player on the first arena's first cell with room (the seed is random: cover or a ramp may stand there), looking across it. */
		bool EnterArena()
		{
			Arena = Builder->GetArenas()[0];
			const FVector Center = GetArenaCenter(*Arena);
			for (const FLevelCell& Cell : Arena->Cells)
			{
				const FVector Spot = Builder->GetGeometry().GetCellLocation(Cell);
				const FVector Across = FVector(Center.X - Spot.X, Center.Y - Spot.Y, 0.0);
				const float Yaw = Across.Size() > 100.0 ? Across.Rotation().Yaw : 0.f;
				if (Player->TeleportTo(Spot + FVector(0.f, 0.f, 100.f), FRotator(0.f, Yaw, 0.f)))
				{
					Controller->SetControlRotation(FRotator(-10.f, Yaw, 0.f));
					return true;
				}
			}
			return false;
		}

		/** Live enemies of the world; false if any is not at the level's level or has no extra health. */
		bool EnemiesAtLevel(int32& OutCount) const
		{
			OutCount = 0;
			const int32 Level = Builder->GetDifficultyLevel();
			for (TActorIterator<AEnemyCharacter> It(World.Get()); It; ++It)
			{
				const UHealthComponent* Health = It->FindComponentByClass<UHealthComponent>();
				const UHealthComponent* Base = It->GetClass()->GetDefaultObject<AEnemyCharacter>()->FindComponentByClass<UHealthComponent>();
				if (It->GetEnemyLevel() != Level || !Health || !Base || Health->GetMaxHealth() <= Base->MaxHealth)
				{
					return false;
				}
				++OutCount;
			}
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunFlowTest, "TypicalShooter.Run.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRunFlowTest::RunTest(const FString& Parameters)
{
	using namespace RunFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the run's first level"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("Run level 1 at the first run level's level, in its biome"), 1.0, [State]()
	{
		return State->Builder->GetRunLevelNumber() == 1 && State->Builder->GetDifficultyLevel() == State->Builder->Run->Levels[0].Level
			&& State->BiomeOfRunLevel(0);
	});
	WaitUntil(this, State, TEXT("The arenas' loot and enemies at that level"), 1.0, [State]() { return State->ArenasAtLevel(); });
	WaitUntil(this, State, TEXT("The main exit leads to run level 2"), 1.0, [State]()
	{
		return State->Builder->GetExits()[0]->GetNextParams().RunLevelNumber == 2;
	});
	WaitUntil(this, State, TEXT("The main exit's lift in its destination's lift style"), 1.0, [State]()
	{
		const ULevelBiome* Next = State->Builder->GetExits()[0]->GetNextParams().Biome;
		State->ExitLift = State->Builder->GetRoomStyle(State->Builder->GetLayout().MainExit);
		return Next && State->ExitLift.Get() == Next->Rooms.ElevatorStyle;
	});
	// Let the game viewport draw a few frames before the first screenshot.
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.f));
	Screenshot(State, TEXT("RunFlow_Entrance"));
	WaitUntil(this, State, TEXT("The player looks over the first arena"), 1.0, [State]() { return State->LookOverArena(); });
	Screenshot(State, TEXT("RunFlow_FirstArena"));

	WaitUntil(this, State, TEXT("The player stands before the main exit"), 1.0, [State]() { return State->StandBeforeExit(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("E at the open exit"), 1.0, [State]()
	{
		State->SendKey(EKeys::E, IE_Pressed);
		State->SendKey(EKeys::E, IE_Released);
		return true;
	});
	WaitUntil(this, State, TEXT("Run level 2 at the second run level's level, in one of its biomes"), 5.0, [State]()
	{
		return State->Builder->GetRunLevelNumber() == 2 && State->Builder->GetDifficultyLevel() == State->Builder->Run->Levels[1].Level
			&& State->BiomeOfRunLevel(1);
	});
	WaitUntil(this, State, TEXT("The entrance in the lift style the exit had: a seamless ride"), 1.0, [State]()
	{
		return State->ExitLift.IsValid() && State->Builder->GetRoomStyle(State->Builder->GetLayout().Entrance) == State->ExitLift.Get();
	});
	WaitUntil(this, State, TEXT("The arenas' loot and enemies at the higher level"), 1.0, [State]() { return State->ArenasAtLevel(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("The player enters an arena"), 1.0, [State]() { return State->EnterArena(); });
	WaitUntil(this, State, TEXT("The arena fights"), 5.0, [State]() { return State->Arena.IsValid() && State->Arena->IsFighting(); });
	WaitUntil(this, State, TEXT("Its enemies come at the level's level, with more health"), 15.0, [this, State]()
	{
		int32 Count = 0;
		const bool bAtLevel = State->EnemiesAtLevel(Count);
		if (!bAtLevel)
		{
			AddError(TEXT("An enemy is not at the level's level or has no extra health"));
			State->bFailed = true;
		}
		return Count > 0;
	});
	Screenshot(State, TEXT("RunFlow_Arena"));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	PlayerMortalityTestGuard::RestoreMortality();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
