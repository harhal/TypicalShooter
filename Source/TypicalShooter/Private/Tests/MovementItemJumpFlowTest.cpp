// The double jump of the game on a client of a listen server in Play In Editor (ItemUpgrades R24, R26): the client predicts the jump
// in the air and the server agrees with it. Key events don't reach the client's viewport: the input is injected.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/ItemExampleContent.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"

namespace MovementItemJumpFlowTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<ATypicalShooterCharacter> Client;
		TWeakObjectPtr<ATypicalShooterCharacter> Server;
		double WaitStarted = 0.0;
		int32 ClientJumps = 0;
		int32 ServerJumps = 0;
		float LargestGap = 0.f;

		bool TryResolve()
		{
			UWorld* ClientWorld = NetPIETest::FindWorld(NM_Client);
			UWorld* ServerWorld = NetPIETest::FindWorld(NM_ListenServer);
			const APlayerController* Controller = ClientWorld ? ClientWorld->GetFirstPlayerController() : nullptr;
			Client = Controller ? Cast<ATypicalShooterCharacter>(Controller->GetPawn()) : nullptr;
			if (!Client.IsValid() || !ServerWorld)
			{
				return false;
			}
			for (ATypicalShooterCharacter* Character : TActorRange<ATypicalShooterCharacter>(ServerWorld))
			{
				Server = Character->GetController() && !Character->IsLocallyControlled() ? Character : Server.Get();
			}
			return Server.IsValid() && Server->GetCharacterMovement()->IsMovingOnGround() && Client->GetCharacterMovement()->IsMovingOnGround();
		}

		bool IsReady() const { return Client.IsValid() && Server.IsValid(); }

		/** Puts the game's double jump into the opened jump slot of the client's character. */
		bool GiveDoubleJump() const
		{
			UInventoryComponent* Inventory = Server->FindComponentByClass<UInventoryComponent>();
			const int32 Slot = Server->FindComponentByClass<UItemBuildComponent>()->FindSlot(ItemBuildTags::Item_Role_Jump);
			const UItemDefinition* Definition = ItemExampleContent::Load(TEXT("DoubleJump"));
			Inventory->OpenArea(Slot);
			return Definition && Inventory->AddItem(Definition->Manifest, Inventory->GetSlotLayout()->Slots[Slot].Location);
		}

		/** Holds the client's jump button for this frame. */
		void Hold() const
		{
			const FObjectProperty* Property = FindFProperty<FObjectProperty>(ATypicalShooterCharacter::StaticClass(), TEXT("JumpAction"));
			const UInputAction* Action = Cast<UInputAction>(Property->GetObjectPropertyValue_InContainer(Client.Get()));
			const APlayerController* Controller = Client->GetController<APlayerController>();
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer())->InjectInputForAction(Action, FInputActionValue(true), {}, {});
		}

		void Watch()
		{
			ClientJumps = FMath::Max(ClientJumps, Client->JumpCurrentCount);
			ServerJumps = FMath::Max(ServerJumps, Server->JumpCurrentCount);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpFlowTest, "TypicalShooter.Movement.ItemJump.ClientDoubleJump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMovementItemJumpFlowTest::RunTest(const FString& Parameters)
{
	using namespace MovementItemJumpFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	// Runs Fn every frame for Seconds.
	const auto For = [State](const double Seconds, TFunction<void()> Fn)
	{
		const TSharedRef<double> Started = MakeShared<double>(0.0);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Seconds, Started, Fn = MoveTemp(Fn)]()
		{
			*Started = *Started == 0.0 ? FPlatformTime::Seconds() : *Started;
			if (State->IsReady())
			{
				Fn();
				State->Watch();
			}
			return !State->IsReady() || FPlatformTime::Seconds() - *Started > Seconds;
		}));
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			TestTrue(TEXT("The double jump lies in the slot"), State->GiveDoubleJump());
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("Listen server PIE did not provide a client on the ground within 20 s."));
			return true;
		}
		return false;
	}));
	For(1.0, []() {}); // the item reaches the client
	For(0.1, [State]() { State->Hold(); });
	For(0.2, []() {});
	For(0.1, [State]() { State->Hold(); });
	For(0.15, []() {});
	For(0.05, [State]()
	{
		State->LargestGap = FMath::Max(State->LargestGap, FMath::Abs(State->Client->GetActorLocation().Z - State->Server->GetActorLocation().Z));
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		TestEqual(TEXT("The client jumps twice"), State->ClientJumps, 2);
		TestEqual(TEXT("... and so does the server"), State->ServerJumps, 2);
		TestTrue(FString::Printf(TEXT("They agree where the character is (%.0f cm apart)"), State->LargestGap), State->LargestGap < 60.f);
		return true;
	}));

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
