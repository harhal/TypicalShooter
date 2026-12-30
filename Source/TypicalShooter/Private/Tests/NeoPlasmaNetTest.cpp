// A NeoPlasma core over the network (NeoPlasma R8) in Play In Editor on Lvl_TestSandbox as a listen server with a client: the client
// takes it with its interact key, a third player joins and sees it in the hands, the client's fire key puts it down, it goes off for everybody.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Carry/CarryTags.h"
#include "Carry/HandsComponent.h"
#include "Editor.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerState.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/NeoPlasmaTestFixture.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"

namespace NeoPlasmaNetTest
{
	struct FNetScene
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<ANeoPlasmaCore> Core;
		/** Id of the client's player on every machine. */
		int32 CarrierId = INDEX_NONE;
		FString Missing;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }

		/** The clients whose player has a body. */
		static TArray<UWorld*> Clients()
		{
			TArray<UWorld*> Found;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
				const APlayerController* Local = World && World->GetNetMode() == NM_Client ? World->GetFirstPlayerController() : nullptr;
				if (Local && Local->GetPawn() && Local->PlayerState)
				{
					Found.Add(World);
				}
			}
			return Found;
		}

		/** World's copy of the client's player. */
		APawn* Carrier(const UWorld* World) const
		{
			for (TActorIterator<APawn> It(World); It; ++It)
			{
				if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerId() == CarrierId)
				{
					return *It;
				}
			}
			return nullptr;
		}

		static ANeoPlasmaCore* CopyIn(const UWorld* World)
		{
			const TActorIterator<ANeoPlasmaCore> It(World);
			return It ? *It : nullptr;
		}

		/** A core by the feet of the client's player. */
		bool Drop()
		{
			CarrierId = Clients()[0]->GetFirstPlayerController()->PlayerState->GetPlayerId();
			const APawn* Pawn = Carrier(Server());
			if (!Pawn)
			{
				return false;
			}
			Core = ANeoPlasmaCore::Drop(*Server(), NeoPlasmaTest::LoadCoreClass(), FTransform(Pawn->GetActorLocation() + 90.0 * Pawn->GetActorForwardVector()),
				FVector::ZeroVector, 1.f);
			return Core.IsValid();
		}

		bool IsOffered() const
		{
			const UInteractionComponent* Interaction = Carrier(Clients()[0])->FindComponentByClass<UInteractionComponent>();
			return Interaction->GetSelectedCandidate() && Interaction->GetSelectedCandidate() == CopyIn(Clients()[0]);
		}

		static void Send(const FKey& Key, const EInputEvent Event)
		{
			UGameViewportClient* Viewport = Clients()[0]->GetGameViewport();
			Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), Key, Event, FPlatformTime::Cycles64()));
		}

		/** World shows the core in the hands of the client's player, and that player unable to shoot. */
		bool SeesItCarried(const UWorld* World)
		{
			const APawn* Pawn = Carrier(World);
			const ANeoPlasmaCore* Copy = CopyIn(World);
			const UHandsComponent* Hands = UHandsComponent::Find(Pawn);
			if (!Copy || !Hands)
			{
				Missing = FString::Printf(TEXT("%s: core %d, player %d"), *World->GetName(), Copy != nullptr, Pawn != nullptr);
				return false;
			}
			const FVector Held = Pawn->GetActorTransform().InverseTransformPosition(Copy->GetActorLocation());
			const bool bHeld = Hands->GetCarried() == Copy && Held.Equals(Hands->HoldOffset, 1.0);
			const bool bBody = Copy->GetBall()->IsSimulatingPhysics() || Copy->GetBall()->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
			const UAbilitySystemComponent* Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<APawn*>(Pawn));
			const bool bTag = Asc->HasMatchingGameplayTag(CarryTags::State_HandsFull);
			Missing = FString::Printf(TEXT("%s: carried %d, at %s, a body of its own %d, tag %d"), *World->GetName(), Hands->IsFull(), *Held.ToString(), bBody, bTag);
			return bHeld && !bBody && bTag;
		}

		/** World shows it on the floor where the server has it, the hands empty. */
		bool SeesItLying(const UWorld* World)
		{
			const APawn* Pawn = Carrier(World);
			const ANeoPlasmaCore* Copy = CopyIn(World);
			const bool bEmpty = !UHandsComponent::Find(Pawn)->IsFull() && Copy && !Copy->GetAttachParentActor();
			const double Off = Copy && Core.IsValid() ? FVector::Dist(Copy->GetActorLocation(), Core->GetActorLocation()) : UE_BIG_NUMBER;
			const bool bBody = Copy && Copy->GetBall()->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
			Missing = FString::Printf(TEXT("%s: hands empty %d, %.0f cm off, a body %d"), *World->GetName(), bEmpty, Off, bBody);
			return bEmpty && bBody && Off < 10.0;
		}

		bool Everybody(const TFunctionRef<bool(const UWorld*)> Sees) const
		{
			TArray<UWorld*> Worlds = Clients();
			Worlds.Add(Server());
			return !Worlds.ContainsByPredicate([&Sees](const UWorld* World) { return !Sees(World); });
		}

		static bool SeesThePool(const UWorld* World) { return !CopyIn(World) && bool(TActorIterator<AEnemyPlasmaPool>(World)); }
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FNetScene>& Scene, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, Scene, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			Scene->StepStarted = Scene->StepStarted == 0.0 ? Now : Scene->StepStarted;
			const bool bDone = Scene->bFailed || Condition();
			if (!bDone && Now - Scene->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (%s)"), Timeout, *What, *Scene->Missing));
				Scene->bFailed = true;
			}
			if (bDone || Scene->bFailed)
			{
				Scene->StepStarted = 0.0;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaNetTest, "TypicalShooter.NeoPlasma.Replicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNeoPlasmaNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = MakeShared<FNetScene>();
	Scene->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, Scene, TEXT("A listen server with a client"), 30.0, []() { return FNetScene::Server() && FNetScene::Clients().Num() == 1; });
	WaitUntil(this, Scene, TEXT("A core before the client's player"), 5.0, [Scene]() { return Scene->Drop(); });
	WaitUntil(this, Scene, TEXT("The client is offered it"), 10.0, [Scene]() { return Scene->IsOffered(); });
	WaitUntil(this, Scene, TEXT("It presses the interact key"), 1.0, []() { FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Pressed); return true; });
	WaitUntil(this, Scene, TEXT("Both see it in the hands"), 5.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItCarried(World); }); });
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []()
	{
		FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Released);
		GEditor->RequestLateJoin();
		return true;
	});
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see it in the hands"), 10.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItCarried(World); }); });
	WaitUntil(this, Scene, TEXT("The client presses fire"), 1.0, []() { FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Pressed); return true; });
	WaitUntil(this, Scene, TEXT("All three see it on the floor"), 5.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItLying(World); }); });
	WaitUntil(this, Scene, TEXT("Shot, it goes off"), 1.0, [Scene]()
	{
		FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Released);
		NeoPlasmaTest::Shoot(*Scene->Core);
		return true;
	});
	WaitUntil(this, Scene, TEXT("All three see the pool, no core"), 3.0, [Scene]() { return Scene->Everybody(&FNetScene::SeesThePool); });

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Scene]()
	{
		Scene->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
