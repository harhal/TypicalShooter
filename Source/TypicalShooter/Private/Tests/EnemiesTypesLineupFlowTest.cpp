// The enemy types side by side in Play In Editor on Lvl_TestSandbox (enemy tactics R20): summoner, cyber dog, imp drone,
// BP_Enemy (shooter), caster, hacker and buffer stand in a row in front of the player, without AI. Every type has its
// grey box look built, the shooter's mannequin is painted in the body colour. In a rendering editor it saves Saved/Screenshots/WindowsEditor/EnemyTypesFlow_Lineup.png and the
// same view in shades of grey, EnemyTypesFlow_LineupGrey.png (the art direction's check: enemies still stand out).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemySummoner.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Widgets/SViewport.h"
#include "Tests/TestMaps.h"

namespace EnemiesTypesLineupFlowTest
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APawn> Player;
		TArray<TWeakObjectPtr<AEnemyCharacter>> Enemies;
		static constexpr int32 ShooterIndex = 3; // BP_Enemy in the middle of the row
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
			const FCollisionQueryParams Params(SCENE_QUERY_STAT(LineupFloor), false, Player.Get());
			return World->LineTraceSingleByChannel(Hit, Point + FVector(0, 0, 100), Point - FVector(0, 0, 1000), ECC_Visibility, Params)
				? Hit.ImpactPoint.Z : Point.Z;
		}

		/** The types in a row ahead on the player's floor, facing the player, standing still (no AI). */
		bool SpawnLineup()
		{
			TArray<UClass*> Classes = {
				AEnemySummoner::StaticClass(), AEnemyCyberDog::StaticClass(), AEnemyImpDrone::StaticClass(),
				LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C")),
				AEnemyCaster::StaticClass(), AEnemyHacker::StaticClass(), AEnemyBuffer::StaticClass()};
			const FVector Forward = Player->GetActorForwardVector().GetSafeNormal2D();
			const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
			const FVector Centre = Player->GetActorLocation() + Forward * 450.0 - Right * 100.0; // left of the level's big sphere
			for (int32 Index = 0; Index < Classes.Num(); ++Index)
			{
				if (!Classes[Index])
				{
					return false;
				}
				FVector Location = Centre + Right * (Index - 0.5 * (Classes.Num() - 1)) * 85.0;
				Location.Z = FloorAt(Location + FVector(0.0, 0.0, 100.0)) + Classes[Index]->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() + 2.0;
				const FTransform Transform((-Forward).Rotation(), Location);
				AEnemyCharacter* Enemy = World->SpawnActorDeferred<AEnemyCharacter>(Classes[Index], Transform, nullptr, nullptr,
					ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
				Enemy->GetCharacterMovement()->bRunPhysicsWithNoController = true; // lands without AI
				Enemy->FinishSpawning(Transform);
				Enemies.Add(Enemy);
			}
			return true;
		}

		bool LooksBuilt() const
		{
			for (const TWeakObjectPtr<AEnemyCharacter>& Enemy : Enemies)
			{
				const UEnemyLookComponent* Look = Enemy.IsValid() ? Enemy->GetLook() : nullptr;
				if (!Look || Look->GetPartMeshes().Num() != Look->Look.Parts.Num() || Look->GetPartMeshes().IsEmpty())
				{
					return false;
				}
			}
			return !Enemies.IsEmpty();
		}

		/** BP_Enemy's mannequin wears the body colour (a dynamic instance of the grey box material). */
		bool ShooterTinted() const
		{
			const USkeletalMeshComponent* Mesh = !Enemies.IsValidIndex(ShooterIndex) || !Enemies[ShooterIndex].IsValid() ? nullptr : Enemies[ShooterIndex]->GetMesh();
			return Mesh && Mesh->GetNumMaterials() > 0 && Mesh->GetMaterial(0)->IsA<UMaterialInstanceDynamic>();
		}
	};

	/** The game viewport of World as Saved/Screenshots/WindowsEditor/<Name>.png and <Name>Grey.png (rendering editors). */
	void SaveViewportShots(UWorld* World, const TCHAR* Name)
	{
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		const TSharedPtr<SViewport> Widget = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
		TArray<FColor> Pixels;
		FIntVector Size = FIntVector::ZeroValue;
		if (!Widget.IsValid() || !FSlateApplication::Get().TakeScreenshot(Widget.ToSharedRef(), Pixels, Size))
		{
			return;
		}
		TArray<FColor> Grey = Pixels;
		for (int32 Index = 0; Index < Pixels.Num(); ++Index)
		{
			Pixels[Index].A = 255;
			const FColor& C = Pixels[Index];
			const uint8 Luma = uint8(FMath::Clamp(0.299f * C.R + 0.587f * C.G + 0.114f * C.B, 0.f, 255.f));
			Grey[Index] = FColor(Luma, Luma, Luma, 255);
		}
		const FString Base = FPaths::ScreenShotDir() / FString(Name);
		FImageUtils::SaveImageAutoFormat(*(Base + TEXT(".png")), FImageView(Pixels.GetData(), Size.X, Size.Y));
		FImageUtils::SaveImageAutoFormat(*(Base + TEXT("Grey.png")), FImageView(Grey.GetData(), Size.X, Size.Y));
	}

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
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesLineupFlowTest, "TypicalShooter.Enemies.Types.LineupFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnemiesTypesLineupFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesLineupFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("PIE has the player pawn"), 15.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The seven types stand in a row"), 1.0, [State]() { return State->SpawnLineup(); });
	WaitUntil(this, State, TEXT("Every type has its look built"), 2.0, [State]() { return State->LooksBuilt(); });
	WaitUntil(this, State, TEXT("The shooter's mannequin wears the body colour"), 1.0, [State]() { return State->ShooterTinted(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.5f)); // they land
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		if (!State->bFailed)
		{
			SaveViewportShots(State->World.Get(), TEXT("EnemyTypesFlow_Lineup"));
		}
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
	return true;
}

#endif
