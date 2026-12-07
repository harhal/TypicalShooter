// End-to-end level generation check in Play In Editor on Lvl_Generated (LevelGeneration, iteration 18): the level is
// built around the player, the waves are cleared, the exits open, E at an exit rebuilds the level in place and the
// player stands at the new entrance with the same pawn and inventory. In a rendering editor it saves
// Saved/Screenshots/WindowsEditor/LevelGenFlow_Exit.png (the exit sign). Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelExit.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "UnrealClient.h"

namespace LevelGenFlowTest
{
	const TCHAR* GeneratedMap = TEXT("/Game/LevelGen/Lvl_Generated");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelBuilder> Builder;
		TWeakObjectPtr<ALevelExit> Exit;
		int32 ItemCount = 0;
		int32 FirstSeed = 0;
		double StepStarted = 0.0;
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
			for (TActorIterator<ALevelBuilder> It(World.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Player.IsValid() && Builder.IsValid() && Builder->GetExits().Num() > 0 && Builder->GetWaveSpawner();
		}

		int32 CountItems() const
		{
			const UInventoryComponent* Inventory = Player.IsValid() ? Player->FindComponentByClass<UInventoryComponent>() : nullptr;
			return Inventory ? Inventory->GetPlacedItems().Num() : -1;
		}

		TArray<AEnemyCharacter*> Enemies() const
		{
			const UEnemyDirectorSubsystem* Director = World.IsValid() ? World->GetSubsystem<UEnemyDirectorSubsystem>() : nullptr;
			return Director ? Director->GetEnemies() : TArray<AEnemyCharacter*>();
		}

		void KillAll() const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 100000.f);
			for (AEnemyCharacter* Enemy : Enemies())
			{
				IShotDamageReceiver::FindOnActor(Enemy)->ReceiveShotDamage(Damage, FHitResult());
			}
		}

		bool PlayerAtEntrance() const
		{
			return Player.IsValid() && Builder.IsValid()
				&& FVector::Dist2D(Player->GetActorLocation(), Builder->GetEntranceLocation()) < 150.0
				&& Player->GetActorLocation().Z > Builder->GetEntranceLocation().Z;
		}

		/** The player in front of Exit (inner side), looking at the door and the sign. */
		bool StandBeforeExit()
		{
			if (!Builder.IsValid() || Builder->GetExits().IsEmpty())
			{
				return false;
			}
			Exit = Builder->GetExits()[0];
			const FRotator Facing(0.f, Exit->GetActorRotation().Yaw, 0.f);
			const FVector Spot = Exit->GetActorLocation() - Facing.Vector() * 300.f + FVector(0.f, 0.f, 100.f);
			Controller->SetControlRotation(FRotator(15.f, Facing.Yaw, 0.f));
			return Player->TeleportTo(Spot, Facing);
		}

		/** Some visible part of the exit renders into custom depth (the interaction outline). */
		bool ExitOutlined() const
		{
			TArray<UPrimitiveComponent*> Primitives;
			if (Exit.IsValid())
			{
				Exit->GetComponents(Primitives);
			}
			return Primitives.ContainsByPredicate([](const UPrimitiveComponent* Primitive) { return Primitive->bRenderCustomDepth; });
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
	};

	/** Polls Condition every frame until it holds; error after Timeout seconds (later waits are skipped). */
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenFlowTest, "TypicalShooter.LevelGen.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLevelGenFlowTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(GeneratedMap));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the level: player, builder, exits, wave spawner"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The player starts at the entrance"), 5.0, [State]()
	{
		State->ItemCount = State->CountItems();
		State->FirstSeed = State->Builder->GetLayout().Seed;
		return State->PlayerAtEntrance();
	});
	WaitUntil(this, State, TEXT("Exits are locked while the waves last"), 1.0, [State]()
	{
		return !State->Builder->GetExits()[0]->IsOpen();
	});
	WaitUntil(this, State, TEXT("All waves come and are killed: the spawner is cleared"), 40.0, [State]()
	{
		State->KillAll();
		return State->Builder->GetWaveSpawner() && State->Builder->GetWaveSpawner()->IsCleared();
	});
	WaitUntil(this, State, TEXT("All exits open"), 2.0, [State]()
	{
		return State->Builder->GetExits().FindByPredicate([](const ALevelExit* Exit) { return !Exit->IsOpen(); }) == nullptr;
	});
	WaitUntil(this, State, TEXT("The player stands before an exit"), 1.0, [State]() { return State->StandBeforeExit(); });
	WaitUntil(this, State, TEXT("The exit is the selected interaction target"), 5.0, [State]()
	{
		const UInteractionComponent* Interaction = State->Player->FindComponentByClass<UInteractionComponent>();
		return Interaction && Interaction->GetSelectedCandidate() == State->Exit.Get();
	});
	WaitUntil(this, State, TEXT("The selected exit is outlined"), 2.0, [State]() { return State->ExitOutlined(); });
	WaitUntil(this, State, TEXT("The player walks 20 m away from the exit"), 1.0, [State]()
	{
		const FVector Away = State->Exit->GetActorLocation() - State->Exit->GetActorForwardVector() * 2000.f + FVector(0.f, 0.f, 300.f);
		return State->Player->TeleportTo(Away, State->Player->GetActorRotation());
	});
	WaitUntil(this, State, TEXT("Far from the exit: not selected, not outlined"), 3.0, [State]()
	{
		const UInteractionComponent* Interaction = State->Player->FindComponentByClass<UInteractionComponent>();
		const AActor* Selected = Interaction ? Interaction->GetSelectedCandidate() : nullptr;
		return Selected != State->Exit.Get() && !State->ExitOutlined();
	});
	WaitUntil(this, State, TEXT("Back before the exit"), 1.0, [State]() { return State->StandBeforeExit(); });
	WaitUntil(this, State, TEXT("The exit is selected again"), 5.0, [State]()
	{
		const UInteractionComponent* Interaction = State->Player->FindComponentByClass<UInteractionComponent>();
		return Interaction && Interaction->GetSelectedCandidate() == State->Exit.Get();
	});
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("LevelGenFlow_Exit"), true, false);
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("E at the open exit"), 1.0, [State]()
	{
		State->SendKey(EKeys::E, IE_Pressed);
		State->SendKey(EKeys::E, IE_Released);
		return true;
	});
	WaitUntil(this, State, TEXT("The level is rebuilt in place: level 1, a new seed"), 5.0, [State]()
	{
		return State->Builder->GetLevelNumber() == 1 && State->Builder->GetLayout().Seed != State->FirstSeed;
	});
	WaitUntil(this, State, TEXT("The same pawn with the same inventory stands at the new entrance"), 5.0, [State]()
	{
		return State->Controller->GetPawn() == State->Player.Get() && State->CountItems() == State->ItemCount && State->PlayerAtEntrance();
	});
	WaitUntil(this, State, TEXT("The new level has locked exits and a fresh wave spawner"), 5.0, [State]()
	{
		const AEnemyWaveSpawner* Spawner = State->Builder->GetWaveSpawner();
		return Spawner && !Spawner->IsCleared() && State->Builder->GetExits().Num() > 0 && !State->Builder->GetExits()[0]->IsOpen();
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
