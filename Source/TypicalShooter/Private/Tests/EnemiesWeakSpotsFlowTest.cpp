// Weak spots over the network (enemy tactics R23-R26) in Play In Editor on Lvl_TestSandbox as a listen server with a
// client: a BP_Enemy in front of the client's player, a server projectile of the client's pawn into its head. The head
// sits at the top of BP_Enemy's capsule, the hit deals x2, the client's enemy copy flashes its head, and only the
// client's player gets the weak spot hit marker. The client's HUD shows its health too (it used to stay empty: the
// replicated health arrived before the health component listened). In a rendering editor it saves
// Saved/Screenshots/WindowsEditor/WeakSpotsFlow_HitMarker.png (the client's view with its HUD right after its head shot).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/HitMarkerComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UI/Widget/HealthCounterWidget.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/SViewport.h"
#include "Tests/TestMaps.h"
#include "Tests/TestShooting.h"

namespace EnemiesWeakSpotsFlowTest
{
	UEnemyWeakSpotComponent* HeadOf(const AActor* Enemy)
	{
		for (UEnemyWeakSpotComponent* Spot : TInlineComponentArray<UEnemyWeakSpotComponent*>(Enemy))
		{
			if (Spot->Kind == EEnemyWeakSpotKind::Head)
			{
				return Spot;
			}
		}
		return nullptr;
	}

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> Server;
		TWeakObjectPtr<APawn> ClientPlayer; // the server's copy of the client's pawn
		TWeakObjectPtr<APawn> ServerPlayer;
		TWeakObjectPtr<AEnemyCharacter> Enemy;
		int32 ClientHeadHits = 0;
		double LastShot = 0.0;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		bool TryResolve()
		{
			Server = NetPIETest::FindWorld(NM_ListenServer);
			if (!Server.IsValid() || !Client())
			{
				return false;
			}
			for (FConstPlayerControllerIterator It = Server->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerController* Controller = It->Get();
				APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
				(Controller && Controller->IsLocalController() ? ServerPlayer : ClientPlayer) = Pawn;
			}
			const APlayerController* Local = Client()->GetFirstPlayerController();
			return ClientPlayer.IsValid() && ServerPlayer.IsValid() && Local && Local->GetPawn();
		}

		/** BP_Enemy 600 cm ahead of the client's player, facing it, held in the air (no fall, no AI move). */
		bool SpawnEnemy()
		{
			UClass* EnemyClass = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C"));
			if (!EnemyClass)
			{
				return false;
			}
			const FVector Forward = ClientPlayer->GetActorForwardVector().GetSafeNormal2D();
			const FTransform Transform((-Forward).Rotation(), ClientPlayer->GetActorLocation() + Forward * 600.0 + FVector(0, 0, 20));
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			Enemy = Server->SpawnActor<AEnemyCharacter>(EnemyClass, Transform, Params);
			if (!Enemy.IsValid())
			{
				return false;
			}
			Enemy->AIControllerClass = nullptr;
			if (AController* Controller = Enemy->GetController())
			{
				Controller->UnPossess();
				Controller->Destroy();
			}
			Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Enemy->GetCharacterMovement()->StopMovementImmediately();
			// Both players look at it.
			for (APawn* Player : { ClientPlayer.Get(), ServerPlayer.Get() })
			{
				if (APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr)
				{
					const FRotator View = (HeadOf(Enemy.Get())->GetComponentLocation() - Player->GetPawnViewLocation()).Rotation();
					Controller->SetControlRotation(View);
					Controller->ClientSetRotation(View);
				}
			}
			return true;
		}

		AEnemyCharacter* EnemyOnClient() const
		{
			for (TActorIterator<AEnemyCharacter> It(Client()); It; ++It)
			{
				return *It;
			}
			return nullptr;
		}

		UHitMarkerComponent* ClientMarkers() const
		{
			const APlayerController* Local = Client() ? Client()->GetFirstPlayerController() : nullptr;
			return UHitMarkerComponent::FindFor(Local ? Local->GetPawn() : nullptr);
		}

		/** A server projectile of Shooter's pawn from its eyes into the enemy's head. */
		void FireAtHead(APawn* Shooter) const
		{
			const FVector From = Shooter->GetPawnViewLocation();
			const FVector To = HeadOf(Enemy.Get())->GetComponentLocation();
			FProjectileShotParams Params = TestShooting::ShotParams();
			Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
			AShotProjectile::SpawnShot(Server.Get(), ATestShotProjectile::StaticClass(), FTransform((To - From).Rotation(), From + (To - From).GetSafeNormal() * 60.0),
				Params, Shooter, Shooter);
		}
	};

	/** The game viewport of World with its HUD, as Saved/Screenshots/WindowsEditor/<Name>.png. A screenshot request would
	 *  take whichever viewport draws first, the editor's included. */
	void SaveViewportShot(UWorld* World, const TCHAR* Name)
	{
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		const TSharedPtr<SViewport> Widget = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
		TArray<FColor> Pixels;
		FIntVector Size = FIntVector::ZeroValue;
		if (Widget.IsValid() && FSlateApplication::Get().TakeScreenshot(Widget.ToSharedRef(), Pixels, Size))
		{
			for (FColor& Pixel : Pixels)
			{
				Pixel.A = 255;
			}
			const FString File = FPaths::ScreenShotDir() / FString(Name) + TEXT(".png");
			FImageUtils::SaveImageAutoFormat(*File, FImageView(Pixels.GetData(), Size.X, Size.Y));
		}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsFlowTest, "TypicalShooter.Enemies.WeakSpots.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnemiesWeakSpotsFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("PIE runs as a listen server, the client's player is in"), 30.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("A BP_Enemy in front of the client's player"), 1.0, [State]() { return State->SpawnEnemy(); });
	WaitUntil(this, State, TEXT("BP_Enemy's head sits at the top of its capsule"), 1.0, [this, State]()
	{
		const UEnemyWeakSpotComponent* Head = HeadOf(State->Enemy.Get());
		const float Top = State->Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float HeadZ = Head ? Head->GetComponentLocation().Z - State->Enemy->GetActorLocation().Z : 0.f;
		AddInfo(FString::Printf(TEXT("Capsule half height %.0f, head at %.0f radius %.0f"), Top, HeadZ, Head ? Head->GetScaledSphereRadius() : 0.f));
		return Head && HeadZ > Top * 0.6f && HeadZ + Head->GetScaledSphereRadius() <= Top + 1.f;
	});
	WaitUntil(this, State, TEXT("The enemy reached the client, which listens to its head"), 10.0, [State]()
	{
		UEnemyWeakSpotComponent* Head = HeadOf(State->EnemyOnClient());
		if (Head)
		{
			Head->GetHitDelegate().AddLambda([State](const UEnemyWeakSpotComponent&, const FVector&) { ++State->ClientHeadHits; });
		}
		return Head != nullptr;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("Head shot: x2 on the server, the client's head flashes, only the client's player gets the marker"), 5.0, [State]()
	{
		const UHitMarkerComponent* Markers = State->ClientMarkers();
		if (!Markers)
		{
			return false;
		}
		// Shoot once a second until the marker arrives (the first may leave before the client has the enemy's head).
		if (Markers->GetReceivedCount() == 0 && FPlatformTime::Seconds() - State->LastShot > 1.0)
		{
			State->LastShot = FPlatformTime::Seconds();
			State->FireAtHead(State->ClientPlayer.Get());
		}
		const UHealthComponent* Health = State->Enemy->GetHealth();
		const bool bDouble = FMath::IsNearlyEqual(FMath::Fmod(Health->GetMaxHealth() - Health->GetHealth(), 20.f), 0.f)
			&& Health->GetHealth() < Health->GetMaxHealth();
		const UHitMarkerComponent* ServerMarkers = UHitMarkerComponent::FindFor(State->ServerPlayer.Get());
		return bDouble && State->ClientHeadHits > 0 && Markers->GetReceivedCount() > 0 && Markers->GetLastMarker().bWeakSpot
			&& ServerMarkers && ServerMarkers->GetReceivedCount() == 0;
	});
	WaitUntil(this, State, TEXT("The client's HUD shows its player's health"), 2.0, [State]()
	{
		for (TObjectIterator<UHealthCounterWidget> It; It; ++It)
		{
			if (It->GetWorld() == FState::Client() && It->GetCachedWidget().IsValid())
			{
				return It->GetBarPercent().Get(0.f) > 0.f;
			}
		}
		return false;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		// One more hit by the client's player right before the screenshot of its view.
		if (!State->bFailed && FApp::CanEverRender())
		{
			State->FireAtHead(State->ClientPlayer.Get());
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			SaveViewportShot(FState::Client(), TEXT("WeakSpotsFlow_HitMarker"));
		}
	}, 0.08f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.8f));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
