// Movement of a client of a listen server in Play In Editor. Key events don't reach the client's viewport: the input is injected.

#pragma once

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

namespace MovementNetTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<ATypicalShooterCharacter> Client;
		TWeakObjectPtr<ATypicalShooterCharacter> Server;
		double WaitStarted = 0.0;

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

		/** Opens the area of the slot of Role for the client's character; the slot. */
		int32 OpenSlot(const FGameplayTag& Role) const
		{
			const int32 Slot = Server->FindComponentByClass<UItemBuildComponent>()->FindSlot(Role);
			Server->FindComponentByClass<UInventoryComponent>()->OpenArea(Slot);
			return Slot;
		}

		/** Puts the game's item DA_Item_<Name> into the opened slot of Role. */
		bool Give(const TCHAR* Name, const FGameplayTag& Role) const
		{
			UInventoryComponent* Inventory = Server->FindComponentByClass<UInventoryComponent>();
			const int32 Slot = OpenSlot(Role);
			const UItemDefinition* Definition = ItemExampleContent::Load(Name);
			return Definition && Inventory->AddItem(Definition->Manifest, Inventory->GetSlotLayout()->Slots[Slot].Location);
		}

		/** Holds the client's button of Action for this frame. */
		void Hold(const UInputAction* Action) const
		{
			const APlayerController* Controller = Client->GetController<APlayerController>();
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer())->InjectInputForAction(Action, FInputActionValue(true), {}, {});
		}

		/** How far apart the client's and the server's characters are. */
		double GetGap() const { return FVector::Dist(Client->GetActorLocation(), Server->GetActorLocation()); }
	};

	/** Starts a listen server with a client; Started runs once both characters stand on the ground. */
	inline void Start(FAutomationTestBase& Test, const TSharedRef<FState>& State, TFunction<void()> Started)
	{
		State->Saved = NetPIETest::FPlaySettings::Read();
		NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
		EnemyWavesTestGuard::DisableEnemyWaves();
		TestMaps::StartPIE(TestMaps::Sandbox);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State, Started = MoveTemp(Started)]()
		{
			State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
			if (State->TryResolve())
			{
				Started();
				return true;
			}
			if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
			{
				Test.AddError(TEXT("Listen server PIE did not provide a client on the ground within 20 s."));
				return true;
			}
			return false;
		}));
	}

	/** Runs Fn every frame for Seconds. */
	inline void For(const TSharedRef<FState>& State, const double Seconds, TFunction<void()> Fn)
	{
		const TSharedRef<double> Started = MakeShared<double>(0.0);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Seconds, Started, Fn = MoveTemp(Fn)]()
		{
			*Started = *Started == 0.0 ? FPlatformTime::Seconds() : *Started;
			if (State->IsReady())
			{
				Fn();
			}
			return !State->IsReady() || FPlatformTime::Seconds() - *Started > Seconds;
		}));
	}

	inline void Finish(const TSharedRef<FState>& State)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		EnemyWavesTestGuard::RestoreEnemyWaves();
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
		{
			State->Saved.Apply();
			return true;
		}));
	}
}

#endif
