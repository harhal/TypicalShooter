// End-to-end cover check in Play In Editor on Lvl_TestSandbox (enemy tactics R6-R12): a half slab in front of the player
// (on flat floor) and a BP_Enemy past it that always takes cover. With the runtime navmesh and the real StateTree it reaches the slab's
// far side (InCover), peeks and fires with its token (Peeking), and leaves when the slab is destroyed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"
#include "TileTestContent.h"

namespace EnemiesCoverFlowTest
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelCover> Cover;
		TWeakObjectPtr<AEnemyCharacter> Enemy;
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
			const APlayerController* Controller = World->GetFirstPlayerController();
			Player = Controller ? Controller->GetPawn() : nullptr;
			return Player.IsValid();
		}

		/** Floor height under Point (Point's own height if nothing is below). */
		double FloorAt(const FVector& Point) const
		{
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(CoverFlowFloor), false, Player.Get());
			return World->LineTraceSingleByChannel(Hit, Point + FVector(0, 0, 200), Point - FVector(0, 0, 1000), ECC_Visibility, Params)
				? Hit.ImpactPoint.Z : Point.Z;
		}

		/** Level floor and a free line from From (on the floor) along Forward: room for the slab and the enemy. */
		bool IsOpenLane(const FVector& From, const FVector& Forward) const
		{
			const FVector Side(-Forward.Y, Forward.X, 0.0);
			for (double Ahead = 0.0; Ahead <= 1100.0; Ahead += 100.0)
			{
				for (const double Aside : {-150.0, 0.0, 150.0})
				{
					if (FMath::Abs(FloorAt(From + Forward * Ahead + Side * Aside) - From.Z) > 5.0)
					{
						return false;
					}
				}
			}
			FCollisionQueryParams Params(SCENE_QUERY_STAT(CoverFlowLane), false, Player.Get());
			const FVector Up(0.0, 0.0, 100.0);
			return !World->SweepTestByChannel(From + Up, From + Forward * 1100.0 + Up, FQuat::Identity, ECC_Pawn,
				FCollisionShape::MakeSphere(80.f), Params);
		}

		/** Puts the player at the start of an open lane: he starts on a platform with ramps around it, and on a ramp the slab
		 *  hides the enemy's line of fire. */
		bool MovePlayerToOpenLane(FVector& OutForward) const
		{
			const FVector Start = Player->GetActorLocation();
			for (const double X : {-1300.0, 1300.0, -1100.0, 1100.0, 0.0})
			{
				for (const double Y : {-1300.0, 1300.0, -1100.0, 1100.0, 0.0})
				{
					FVector From = Start + FVector(X, Y, 0.0);
					From.Z = FloorAt(From);
					for (int32 Step = 0; Step < 8; ++Step)
					{
						OutForward = FVector(1.0, 0.0, 0.0).RotateAngleAxis(45.0 * Step, FVector::UpVector);
						if (IsOpenLane(From, OutForward))
						{
							Player->GetController()->SetControlRotation(OutForward.Rotation());
							return Player->TeleportTo(From + FVector(0.0, 0.0, 100.0), OutForward.Rotation());
						}
					}
				}
			}
			return false;
		}

		/** The slab 700 cm ahead of the player, facing him; the enemy 1000 cm ahead. */
		bool SpawnScene()
		{
			FVector Forward;
			if (!MovePlayerToOpenLane(Forward))
			{
				return false;
			}
			const FVector From = Player->GetActorLocation();
			FVector CoverLocation = From + Forward * 700.0;
			CoverLocation.Z = FloorAt(CoverLocation);
			const FTransform CoverTransform(Forward.Rotation(), CoverLocation);
			ALevelCover* NewCover = World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), CoverTransform);
			// Low cover (enemies crouch behind it): the level's half cover stands full height for now (TileOccupancy R6).
			NewCover->HalfHeight = 110.f;
			NewCover->SetKind(ELevelCoverKind::DestructibleHalf);
			NewCover->FinishSpawning(CoverTransform);
			Cover = NewCover;

			UClass* EnemyClass = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C"));
			if (!EnemyClass)
			{
				return false;
			}
			const FTransform EnemyTransform((-Forward).Rotation(), From + Forward * 1000.0);
			AEnemyCharacter* NewEnemy = World->SpawnActorDeferred<AEnemyCharacter>(EnemyClass, EnemyTransform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			NewEnemy->CoverUse.Pressure = EEnemyCoverUse::Always;
			NewEnemy->bCanRetreat = false;
			NewEnemy->FinishSpawning(EnemyTransform);
			Enemy = NewEnemy;
			return true;
		}

		AEnemyAIController* Controller() const
		{
			return Enemy.IsValid() ? Cast<AEnemyAIController>(Enemy->GetController()) : nullptr;
		}

		bool InTreeState(const TCHAR* Name) const
		{
			return Controller() && Controller()->GetActiveStateNames().Contains(FName(Name));
		}

		bool HoldsSlab() const
		{
			const UEnemyCoverSubsystem* Registry = World->GetSubsystem<UEnemyCoverSubsystem>();
			const TOptional<FEnemyCoverSpotHandle> Handle = Registry ? Registry->GetReservation(Enemy.Get()) : TOptional<FEnemyCoverSpotHandle>();
			return Handle.IsSet() && Handle->Cover == Cover;
		}

		/** Really walked to its stand point (not just "arrived" wherever it stopped). */
		bool IsAtStandPoint() const
		{
			return Controller() && FVector::Dist2D(Enemy->GetActorLocation(), Controller()->GetStandPoint()) <= 100.0;
		}

		/** On the far side of the slab from the player. */
		bool BehindSlab() const
		{
			const FVector Forward = Cover->GetActorForwardVector().GetSafeNormal2D();
			return FVector::DotProduct(Enemy->GetActorLocation() - Cover->GetActorLocation(), Forward) > 0.0;
		}

		FString Describe() const
		{
			const AEnemyAIController* C = Controller();
			if (!C)
			{
				return TEXT("no controller");
			}
			return FString::Printf(TEXT("%s, states %s, at %s, cover %s"), *EnemyTacticalState::Describe(C->GetTacticalState(), C->GetLastRepositionReason()),
				*FString::JoinBy(C->GetActiveStateNames(), TEXT("/"), [](const FName Name) { return Name.ToString(); }),
				*Enemy->GetActorLocation().ToCompactString(), *Cover->GetActorLocation().ToCompactString());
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
			if (State->World.IsValid())
			{
				PIETestWorld::RemoveOtherPlayerPawns(*State->World);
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
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (%s)"), Timeout, *What,
					State->Enemy.IsValid() && State->Cover.IsValid() ? *State->Describe() : TEXT("-")));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverFlowTest, "TypicalShooter.Enemies.Cover.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnemiesCoverFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("PIE has the player pawn"), 15.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("A half slab and an enemy that always takes cover are spawned"), 1.0, [State]() { return State->SpawnScene(); });
	WaitUntil(this, State, TEXT("The enemy reaches the slab's far side: InCover"), 20.0, [State]()
	{
		return State->HoldsSlab() && State->InTreeState(TEXT("InCover")) && State->BehindSlab() && State->IsAtStandPoint();
	});
	WaitUntil(this, State, TEXT("With its token it peeks and fires"), 10.0, [State]()
	{
		return State->InTreeState(TEXT("Peeking")) && State->Enemy->IsFiring();
	});
	WaitUntil(this, State, TEXT("The slab is destroyed: the enemy leaves it"), 3.0, [State]()
	{
		if (!State->Cover->IsBroken())
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10000.f);
			State->Cover->GetDamageReceiver()->ReceiveShotDamage(Damage, FHitResult());
		}
		return State->Controller()->GetLastRepositionReason() == EEnemyRepositionReason::CoverDestroyed
			&& State->InTreeState(TEXT("Open"));
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		if (State->Enemy.IsValid())
		{
			State->Enemy->Destroy();
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
