// End-to-end check of level structures in Play In Editor on Lvl_Rooms (LevelStructures, iteration 16), without enemy
// waves: a level with a lift, a balcony over a tall room and a grate is built; junk on the full price buys a battery at
// the shop, the player walks through a railing's gap and lands in the tall room, stands on a grate seeing through it, and
// rides a lift up. In a rendering editor it saves Saved/Screenshots/WindowsEditor/LevelStructuresFlow_Shop.png,
// _Balcony.png and _Grate.png. Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "Shop/JunkItems.h"
#include "Shop/LevelShopOffer.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "UnrealClient.h"

namespace LevelStructuresFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/LevelGen/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");

	/** A balcony over a tall room: a big arena, the only rooms that rise (BiomeSettings R10). */
	const FLevelOverlook* FindBalcony(const FLevelRoomLayout& Layout)
	{
		return Layout.Overlooks.FindByPredicate([&Layout](const FLevelOverlook& Overlook)
		{
			return Layout.Blocks[Overlook.Room].IsTall();
		});
	}

	bool HasStructures(const FLevelRoomLayout& Layout)
	{
		return FindBalcony(Layout) && !Layout.Grates.IsEmpty()
			&& Layout.Doors.ContainsByPredicate([](const FLevelDoor& Door) { return Door.bLift; });
	}

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<ALevelShopOffer> Offer;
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
			return Player.IsValid() && Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		const FLevelRoomLayout& Layout() const { return Builder->GetLayout(); }
		const FLevelRoomGeometry& Geometry() const { return Builder->GetGeometry(); }
		FLevelCell PlayerCell() const { return Geometry().FindCell(Player->GetActorLocation()); }

		/** Rebuilds the level with the first seed that has a lift, a balcony over a tall arena and a grate. */
		bool BuildWithStructures() const
		{
			const int32 MaxAttempts = GetDefault<ULevelGenSettings>()->MaxAttempts;
			for (int32 Seed = 1; Seed <= 200; ++Seed)
			{
				FLevelRoomLayout Probe;
				if (LevelRooms::Generate(Builder->Rooms, Seed, MaxAttempts, Probe) && HasStructures(Probe))
				{
					return Builder->GenerateAndBuild(Seed) && HasStructures(Layout());
				}
			}
			return false;
		}

		/** Stands still on the ground for Seconds. */
		bool Settled(const double Seconds)
		{
			const double Now = FPlatformTime::Seconds();
			const bool bStill = Player->GetVelocity().Size() < 5.0;
			StandingSince = bStill ? (StandingSince == 0.0 ? Now : StandingSince) : 0.0;
			return bStill && Now - StandingSince > Seconds;
		}

		void Look(const FVector& From, const FVector& At) const
		{
			Controller->SetControlRotation((At - From).Rotation());
		}

		/** The player before the shop's battery offer with its price in junk; the junk moves into the offer. */
		bool PayAtShop()
		{
			for (ALevelShopOffer* Candidate : Builder->GetShopOffers())
			{
				const FPowerResource_ItemFragment* Resource = Candidate->GetGoods().GetFragmentOfType<FPowerResource_ItemFragment>();
				Offer = Resource && Resource->Kind == EPowerResourceKind::Battery ? Candidate : Offer.Get();
			}
			UInventoryComponent* Inventory = Player->FindComponentByClass<UInventoryComponent>();
			if (!Offer.IsValid() || !Inventory)
			{
				return false;
			}
			const FVector Spot = Offer->GetActorLocation() + FVector(150.f, 0.f, 100.f);
			Player->TeleportTo(Spot, FRotator::ZeroRotator);
			Look(Spot, Offer->GetActorLocation());
			for (const FJunkAmount& Amount : Offer->GetPrice())
			{
				for (int32 Index = 0; Index < Amount.Count; ++Index)
				{
					const TOptional<FHhAxialCoord> Free = Inventory->FindFreeLocation();
					UInventoryItem* Junk = Free ? Inventory->AddItem(JunkItems::Make(Amount.Kind), *Free) : nullptr;
					if (!Junk || !Inventory->TransferItemToFreeLocation(Junk, Offer->InventoryComponent))
					{
						return false;
					}
				}
			}
			return true;
		}

		/** The player on the balcony, a step before the railing's gap, looking down into the tall room. */
		bool StandOnBalcony() const
		{
			const FLevelOverlook& Balcony = *FindBalcony(Layout());
			const FVector Centre = Geometry().GetCellLocation(Balcony.Cell);
			const FVector Face = Geometry().GetFaceTransform(Balcony.Cell, Balcony.Dir).GetLocation();
			const FVector Spot = FMath::Lerp(Centre, Face, 0.2f) + FVector(0.f, 0.f, 100.f);
			const FRotator Out(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Balcony.Dir)), 0.f);
			Controller->SetControlRotation(FRotator(-15.f, Out.Yaw, 0.f));
			return Player->TeleportTo(Spot, Out);
		}

		FLevelCell BalconyRoomCell() const
		{
			const FLevelOverlook& Balcony = *FindBalcony(Layout());
			return LevelCells::GetNeighbor(LevelCells::GetNeighbor(Balcony.Cell, Balcony.Dir), ELevelCellDir::Down);
		}

		bool StandOnGrate() const
		{
			// The centre: under a corridor's grate the corners are chamfer walls.
			const FVector Spot = Geometry().GetCellLocation(Layout().Grates[0]) + FVector(0.f, 0.f, 120.f);
			Controller->SetControlRotation(FRotator(-75.f, 0.f, 0.f));
			return Player->TeleportTo(Spot, FRotator::ZeroRotator);
		}

		/** What the last sight check hit. */
		mutable FString LastHit;

		/** Sight from the player's feet down passes the grate: the first thing hit is the floor below it. */
		bool SeesThroughGrate() const
		{
			const FVector Feet = Player->GetActorLocation() - FVector(0.f, 0.f, 80.f);
			FHitResult Hit;
			FCollisionQueryParams Query;
			Query.AddIgnoredActor(Player.Get());
			const bool bHit = World->LineTraceSingleByChannel(Hit, Feet, Feet - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Query);
			const float LowerFloor = Geometry().GetCellLocation(LevelCells::GetNeighbor(Layout().Grates[0], ELevelCellDir::Down)).Z;
			LastHit = bHit ? FString::Printf(TEXT("%s at Z %.0f, lower floor %.0f"), *GetNameSafe(Hit.GetActor()), Hit.Location.Z, LowerFloor) : TEXT("nothing");
			return bHit && FMath::Abs(Hit.Location.Z - LowerFloor) < 60.f;
		}

		ALevelLift* Lift() const { return Builder->GetLifts().IsEmpty() ? nullptr : Builder->GetLifts()[0].Get(); }

		bool StandOnLift() const
		{
			ALevelLift* Shaft = Lift();
			return Shaft && Shaft->GetRestingFloor() == 0
				&& Player->TeleportTo(Shaft->GetActorLocation() + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelStructuresFlowTest, "TypicalShooter.LevelStructures.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLevelStructuresFlowTest::RunTest(const FString& Parameters)
{
	using namespace LevelStructuresFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the level"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("Rebuilt with a lift, a balcony over a tall room and a grate"), 10.0, [State]() { return State->BuildWithStructures(); });

	WaitUntil(this, State, TEXT("The battery's price in junk goes into its offer"), 2.0, [State]() { return State->PayAtShop(); });
	WaitUntil(this, State, TEXT("The offer is sold: a battery in it, the junk gone"), 2.0, [State]()
	{
		const TArray<TPair<UInventoryItem*, FHhAxialCoord>> Items = State->Offer->InventoryComponent->GetPlacedItems();
		return State->Offer->IsSold() && Items.Num() == 1 && !JunkItems::GetKind(Items[0].Key).IsSet();
	});
	Screenshot(State, TEXT("LevelStructuresFlow_Shop"));

	WaitUntil(this, State, TEXT("The player stands on a balcony before the railing"), 1.0, [State]() { return State->StandOnBalcony(); });
	WaitUntil(this, State, TEXT("and settles there"), 5.0, [State]() { return State->Settled(0.5); });
	Screenshot(State, TEXT("LevelStructuresFlow_Balcony"));
	WaitUntil(this, State, TEXT("Walking out through the railing's gap the player lands in the tall room below"), 8.0, [State]()
	{
		State->Player->AddMovementInput(FRotator(0.f, State->Controller->GetControlRotation().Yaw, 0.f).Vector(), 1.f);
		return State->PlayerCell() == State->BalconyRoomCell() && FMath::Abs(State->Player->GetVelocity().Z) < 1.0;
	});

	WaitUntil(this, State, TEXT("The player is put on a grate"), 1.0, [State]() { return State->StandOnGrate(); });
	WaitUntil(this, State, TEXT("and stands on it (does not fall through)"), 5.0, [State]()
	{
		return State->Settled(1.0) && State->PlayerCell() == State->Layout().Grates[0];
	});
	WaitUntil(this, State, TEXT("Sight passes through the grate"), 1.0, [this, State]()
	{
		const bool bSees = State->SeesThroughGrate();
		if (!bSees)
		{
			AddInfo(TEXT("Sight hit: ") + State->LastHit);
		}
		return bSees;
	});
	Screenshot(State, TEXT("LevelStructuresFlow_Grate"));

	WaitUntil(this, State, TEXT("The player steps on a lift at its lower floor"), 5.0, [State]() { return State->StandOnLift(); });
	WaitUntil(this, State, TEXT("The lift carries the player up"), 12.0, [State]()
	{
		const ALevelLift* Lift = State->Lift();
		return Lift->GetRestingFloor() == 1 && State->Player->GetActorLocation().Z > Lift->GetActorLocation().Z + Lift->Rise;
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
