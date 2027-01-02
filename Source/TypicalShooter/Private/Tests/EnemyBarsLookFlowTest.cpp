// The bars and the outline as the player sees them (push and stun R19-R20c), in Play In Editor on Lvl_TestSandbox: an untouched,
// a hurt, a building up, a stunned and a stunned enemy behind a wall stand in a row without AI, then the boss is stunned. In a rendering
// editor it saves Saved/Screenshots/WindowsEditor/EnemyBars_Row.png and EnemyBars_Boss.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PushTestHits.h"
#include "Tests/TestMaps.h"
#include "Widgets/SViewport.h"

namespace EnemyBarsLookFlowTest
{
	/** Who stands in the row, from left to right. */
	enum EInRow { Untouched, Hurt, BuildingUp, Stunned, BehindWall, Count };

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APawn> Player;
		TArray<TWeakObjectPtr<AEnemyCharacter>> Row;
		TWeakObjectPtr<AEnemyCharacter> Boss;
		double StepStarted = 0.0;
		bool bFailed = false;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			const APlayerController* Controller = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			Player = Controller ? Controller->GetPawn() : nullptr;
			return Player.IsValid();
		}

		FVector Ahead(const double Forward, const double Right) const
		{
			return Player->GetActorLocation() + Player->GetActorForwardVector().GetSafeNormal2D() * Forward + Player->GetActorRightVector().GetSafeNormal2D() * Right;
		}

		/** Facing the player, without AI. */
		AEnemyCharacter* Spawn(UClass* Class, const FVector& Place) const
		{
			if (!Class)
			{
				return nullptr;
			}
			FVector Location = Place;
			const ACharacter* Default = Class->GetDefaultObject<ACharacter>();
			Location.Z += Default->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight() + 5.0;
			const FTransform Transform((Player->GetActorLocation() - Place).GetSafeNormal2D().Rotation(), Location);
			AEnemyCharacter* Enemy = World->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
			Enemy->GetCharacterMovement()->bRunPhysicsWithNoController = true;
			Enemy->FinishSpawning(Transform);
			return Enemy;
		}

		bool SpawnRow()
		{
			using namespace EnemyTypesTestContent;
			const TArray<UClass*> Classes = {LoadTypeClass(Caster), LoadTypeClass(Enforcer), LoadTypeClass(Scavenger), LoadTypeClass(Enforcer), LoadTypeClass(Enforcer)};
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Row.Add(Spawn(Classes[Index], Ahead(650.0, (Index - 0.5 * (Count - 1)) * 170.0 - 200.0)));
			}
			// Hides the right half of the last one.
			AStaticMeshActor* Wall = World->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Ahead(450.0, 147.0)));
			Wall->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Wall->FinishSpawning(FTransform(Player->GetActorRotation(), Ahead(450.0, 147.0), FVector(0.2, 1.0, 3.0)));
			return !Row.Contains(nullptr);
		}

		const FEnemyBars* FindBars(const AActor* Enemy) const
		{
			const FHudEnemy* Found = World->GetSubsystem<UEnemyBarsSubsystem>()->GetHudEnemies().FindByPredicate([Enemy](const FHudEnemy& Each) { return Each.Actor == Enemy; });
			return Found && Found->Bars.GetOpacity(ServerClock::Now(World.Get()), EnemyBarsTest::Look()) > 0.f ? &Found->Bars : nullptr;
		}

		void HitRow() const
		{
			for (const int32 Index : {Hurt, Stunned})
			{
				Row[Index]->GetHealth()->Lose(0.4f * Row[Index]->GetHealth()->GetMaxHealth());
			}
			PushTest::HitWithStun(*Row[BuildingUp], 0.9f);
			PushTest::Stun(*Row[Stunned]);
			PushTest::Stun(*Row[BehindWall]);
		}

		bool RowIsShown() const
		{
			const double Now = ServerClock::Now(World.Get());
			return !FindBars(Row[Untouched].Get()) && FindBars(Row[Hurt].Get()) && FindBars(Row[BuildingUp].Get()) && FindBars(Row[Stunned].Get())
				&& FindBars(Row[Stunned].Get())->GetStun().IsStunned(Now) && !FindBars(Row[BuildingUp].Get())->GetStun().IsStunned(Now);
		}

		void DestroyRow()
		{
			for (const TWeakObjectPtr<AEnemyCharacter>& Each : Row)
			{
				if (Each.IsValid())
				{
					Each->Destroy();
				}
			}
		}

		void SaveShot(const TCHAR* Name) const
		{
			UGameViewportClient* Viewport = World.IsValid() ? World->GetGameViewport() : nullptr;
			const TSharedPtr<SViewport> Widget = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
			TArray<FColor> Pixels;
			FIntVector Size = FIntVector::ZeroValue;
			if (!bFailed && Widget.IsValid() && FSlateApplication::Get().TakeScreenshot(Widget.ToSharedRef(), Pixels, Size))
			{
				for (FColor& Each : Pixels)
				{
					Each.A = 255;
				}
				FImageUtils::SaveImageAutoFormat(*(FPaths::ScreenShotDir() / FString(Name) + TEXT(".png")), FImageView(Pixels.GetData(), Size.X, Size.Y));
			}
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			if (State->bFailed || Condition())
			{
				State->StepStarted = 0.0;
				return true;
			}
			if (Now - State->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
			}
			return false;
		}));
	}

	/** Seconds is enough for a picture to settle. */
	void Shoot(const TSharedRef<FState>& State, const TCHAR* Name, const float Seconds)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Seconds));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Name]() { State->SaveShot(Name); return true; }));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsLookFlowTest, "TypicalShooter.CombatHud.EnemyBars.LookFlow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemyBarsLookFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBarsLookFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	WaitUntil(this, State, TEXT("PIE has the player pawn"), 15.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The enemies stand in a row"), 1.0, [State]() { return State->SpawnRow(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.f)); // they land
	WaitUntil(this, State, TEXT("They are hit"), 1.0, [State]() { State->HitRow(); return true; });
	WaitUntil(this, State, TEXT("Each shows what has happened to it, the untouched one nothing"), 0.2, [State]() { return State->RowIsShown(); });
	Shoot(State, TEXT("EnemyBars_Row"), 0.25f);
	WaitUntil(this, State, TEXT("The boss comes"), 1.0, [State]()
	{
		State->DestroyRow();
		State->Boss = State->Spawn(CentaurTest::LoadBossClass(), State->Ahead(1300.0, 0.0));
		return State->Boss.IsValid();
	});
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.f));
	WaitUntil(this, State, TEXT("He is stunned, with no bars overhead"), 1.0, [State]()
	{
		State->Boss->GetHealth()->Lose(0.3f * State->Boss->GetHealth()->GetMaxHealth());
		PushTest::Stun(*State->Boss);
		return !State->FindBars(State->Boss.Get()) && State->Boss->GetPushable()->GetHudStun().IsStunned(ServerClock::Now(State->World.Get()));
	});
	Shoot(State, TEXT("EnemyBars_Boss"), 1.5f);
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
