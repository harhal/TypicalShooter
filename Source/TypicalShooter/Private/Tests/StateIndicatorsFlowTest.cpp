// End-to-end check of state indicators in Play In Editor on Lvl_Rooms as a listen server with a client
// (StateIndicators R5, R6), without enemy waves: every door, mechanism, shop offer, exit and bonus elevator of the
// built level shows its state on the server; the client shows the same for the ones it has; a mechanism door unsealed
// and an arena door locked on the server change on the client. In a rendering editor it saves
// Saved/Screenshots/WindowsEditor/StateIndicatorsFlow_Mechanism.png and _Shop.png. Restores the play settings and loads
// Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Shop/LevelShopOffer.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "UnrealClient.h"

namespace StateIndicatorsFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson");

	/** Every lamp row of an actor (doors have two). */
	TArray<const UStateIndicatorComponent*> RowsOf(const AActor& Actor)
	{
		TArray<UStateIndicatorComponent*> Rows;
		Actor.GetComponents(Rows);
		// The power lamps show sources, not the state (TileStates R38b).
		Rows.RemoveAll([](const UStateIndicatorComponent* Row) { return Row->IsA<ULevelPowerLampsComponent>(); });
		return TArray<const UStateIndicatorComponent*>(Rows);
	}

	/** Whether all of the actor's rows show State; adds what they show to Mismatches if not. */
	bool AllShow(const AActor& Actor, const EStateIndicator State, TArray<FString>& Mismatches)
	{
		const TArray<const UStateIndicatorComponent*> Rows = RowsOf(Actor);
		const bool bOk = !Rows.IsEmpty() && !Rows.ContainsByPredicate([State](const UStateIndicatorComponent* Row) { return Row->GetState() != State; });
		if (!bOk)
		{
			Mismatches.Add(FString::Printf(TEXT("%s: expected %s"), *Actor.GetName(), *UEnum::GetValueAsString(State)));
		}
		return bOk;
	}

	/** What an actor's rows should show by its own (replicated) state. */
	TOptional<EStateIndicator> Expected(const AActor& Actor)
	{
		if (const ALevelDoor* Door = Cast<ALevelDoor>(&Actor))
		{
			return StateIndicatorMapping::ForDoor(Door->GetStates()->GetState(), Door->GetState() == ELevelDoorState::Open || Door->GetState() == ELevelDoorState::RewardRoomWall
				|| Door->IsHeldOpen());
		}
		if (const ALevelMechanism* Mechanism = Cast<ALevelMechanism>(&Actor))
		{
			return StateIndicatorMapping::ForState(Mechanism->GetStates()->GetState());
		}
		if (const ALevelShopOffer* Offer = Cast<ALevelShopOffer>(&Actor))
		{
			return StateIndicatorMapping::ForState(Offer->GetStates()->GetState());
		}
		if (const ALevelExit* Exit = Cast<ALevelExit>(&Actor))
		{
			return StateIndicatorMapping::ForExit(Exit->GetStates()->GetState(), Exit->IsWaiting());
		}
		return {};
	}

	/** Checks every indicated actor of World; returns how many were checked. */
	int32 CheckWorld(UWorld& World, TArray<FString>& Mismatches)
	{
		int32 Checked = 0;
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			const TOptional<EStateIndicator> State = Expected(**It);
			if (State.IsSet())
			{
				AllShow(**It, *State, Mismatches);
				++Checked;
			}
		}
		return Checked;
	}

	/** A level with a mechanism door, an arena door and a shop. */
	bool HasIndicatedDoors(const FLevelRoomLayout& Layout)
	{
		auto HasDoor = [&Layout](const ELevelDoorState Kind)
		{
			return Layout.Doors.ContainsByPredicate([Kind](const FLevelDoor& Door) { return Door.State == Kind; });
		};
		// Awaiting its element (or a puzzle), not held open by a full mechanism.
		const bool bAwaiting = Layout.Doors.ContainsByPredicate([&Layout](const FLevelDoor& Door)
		{
			const int32 Index = static_cast<int32>(&Door - Layout.Doors.GetData());
			return Door.State == ELevelDoorState::Mechanism
				&& !Layout.Mechanisms.ContainsByPredicate([Index](const FLevelMechanismSpot& Spot) { return Spot.Door == Index && Spot.bHolds; });
		});
		return bAwaiting && HasDoor(ELevelDoorState::Arena)
			&& Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::Shop; });
	}

	template <typename T>
	T* FindNear(UWorld& World, const FVector& Location)
	{
		for (TActorIterator<T> It(&World); It; ++It)
		{
			if (It->GetActorLocation().Equals(Location, 1.f))
			{
				return *It;
			}
		}
		return nullptr;
	}

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> Server;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<ALevelDoor> MechanismDoor;
		TWeakObjectPtr<ALevelDoor> ArenaDoor;
		TArray<FString> Mismatches;
		double StepStarted = 0.0;
		bool bFailed = false;

		bool TryResolve()
		{
			Server = NetPIETest::FindWorld(NM_ListenServer);
			if (!Server.IsValid() || !Client())
			{
				return false;
			}
			for (TActorIterator<ALevelRoomsBuilder> It(Server.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		/** Rebuilds the level (the client follows) with the first seed that has what the test looks at. */
		bool BuildWithDoors() const
		{
			const int32 MaxAttempts = GetDefault<ULevelGenSettings>()->MaxAttempts;
			for (int32 Seed = 1; Seed <= 200; ++Seed)
			{
				FLevelRoomLayout Probe;
				if (LevelRooms::Generate(Builder->Rooms, Seed, MaxAttempts, Probe) && HasIndicatedDoors(Probe))
				{
					return Builder->GenerateAndBuild(Seed) && HasIndicatedDoors(Builder->GetLayout());
				}
			}
			return false;
		}

		ALevelDoor* FindDoor(const ELevelDoorState Kind) const
		{
			for (ALevelDoor* Door : Builder->GetDoors())
			{
				if (Door && Door->GetState() == Kind && Door->GetStates()->IsPowered() == (Kind != ELevelDoorState::Mechanism) && !Door->IsArenaLocked())
				{
					return Door;
				}
			}
			return nullptr;
		}

		/** The client's world now (it is replaced when the client loads the map). */
		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		/** The client's copy of a server actor (same place); null if it is not relevant to the client. */
		template <typename T>
		static T* OnClient(const T* Actor)
		{
			UWorld* World = Client();
			return Actor && World ? FindNear<T>(*World, Actor->GetActorLocation()) : nullptr;
		}

		/**
		 * Every player before Target, looking at its lamp row at Height: a screenshot takes whichever PIE viewport draws
		 * first (the server's or the client's), so both look.
		 */
		void LookAt(const AActor& Target, const FVector& WorldOffset, const float Height) const
		{
			int32 Index = 0;
			for (FConstPlayerControllerIterator It = Server->GetPlayerControllerIterator(); It; ++It, ++Index)
			{
				APlayerController* Controller = It->Get();
				APawn* Player = Controller ? Controller->GetPawn() : nullptr;
				if (!Player)
				{
					continue;
				}
				const FVector Side = FVector::CrossProduct(WorldOffset.GetSafeNormal2D(), FVector::UpVector) * (Index * 90.f);
				const FVector Spot = Target.GetActorLocation() + WorldOffset + Side + FVector(0.f, 0.f, 100.f);
				const FRotator View = (Target.GetActorLocation() + FVector(0.f, 0.f, Height) - (Spot + FVector(0.f, 0.f, 60.f))).Rotation();
				Player->TeleportTo(Spot, FRotator(0.f, View.Yaw, 0.f));
				Controller->SetControlRotation(View);
				Controller->ClientSetRotation(View);
			}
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
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s %s"), Timeout, *What, *FString::Join(State->Mismatches, TEXT("; "))));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}

	void Screenshot(const TSharedRef<FState>& State, const TCHAR* Name)
	{
		const FString File = Name;
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, File]()
		{
			if (!State->bFailed && FApp::CanEverRender())
			{
				FScreenshotRequest::RequestScreenshot(File, true, false);
			}
		}, 0.5f));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.8f));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsFlowTest, "TypicalShooter.StateIndicators.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStateIndicatorsFlowTest::RunTest(const FString& Parameters)
{
	using namespace StateIndicatorsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the level, a client joined"), 30.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("Rebuilt with a mechanism door, an arena door and a shop"), 10.0, [State]() { return State->BuildWithDoors(); });
	WaitUntil(this, State, TEXT("Every indicated actor on the server shows its state"), 2.0, [State]()
	{
		State->Mismatches.Reset();
		return CheckWorld(*State->Server, State->Mismatches) > 0 && State->Mismatches.IsEmpty();
	});
	WaitUntil(this, State, TEXT("The client shows the same states (for the actors it has)"), 10.0, [State]()
	{
		State->Mismatches.Reset();
		UWorld* Client = FState::Client();
		return Client && CheckWorld(*Client, State->Mismatches) > 0 && State->Mismatches.IsEmpty();
	});

	WaitUntil(this, State, TEXT("A sealed mechanism door and an arena door"), 1.0, [State]()
	{
		State->MechanismDoor = State->FindDoor(ELevelDoorState::Mechanism);
		State->ArenaDoor = State->FindDoor(ELevelDoorState::Arena);
		return State->MechanismDoor.IsValid() && State->ArenaDoor.IsValid();
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		if (State->bFailed)
		{
			return true;
		}
		State->LookAt(*State->MechanismDoor, State->MechanismDoor->GetActorRotation().RotateVector(FVector(-400.f, 0.f, 0.f)), State->MechanismDoor->Size.Y);
		return true;
	}));
	Screenshot(State, TEXT("StateIndicatorsFlow_Mechanism"));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		const TArray<TObjectPtr<ALevelShopOffer>>& Offers = State->Builder->GetShopOffers();
		if (!State->bFailed && !Offers.IsEmpty() && Offers[0])
		{
			State->LookAt(*Offers[0], FVector(150.f, 0.f, 0.f), 115.f);
		}
		return true;
	}));
	Screenshot(State, TEXT("StateIndicatorsFlow_Shop"));

	WaitUntil(this, State, TEXT("Powered and locked on the server, the client's doors follow"), 5.0, [State]()
	{
		for (ULevelStateComponent* Source : State->MechanismDoor->GetStates()->GetSources())
		{
			Source->SetPowering(true);
		}
		State->ArenaDoor->SetArenaLocked(true);
		const ALevelDoor* Mechanism = FState::OnClient(State->MechanismDoor.Get());
		const ALevelDoor* Arena = FState::OnClient(State->ArenaDoor.Get());
		State->Mismatches.Reset();
		const bool bMechanism = !Mechanism || AllShow(*Mechanism, EStateIndicator::Working, State->Mismatches);
		const bool bArena = !Arena || AllShow(*Arena, EStateIndicator::Fight, State->Mismatches);
		return (Mechanism || Arena) && bMechanism && bArena;
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
