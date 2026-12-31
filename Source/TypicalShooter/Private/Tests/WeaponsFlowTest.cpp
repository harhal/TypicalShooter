// Weapon switching in Play In Editor with real key events (ItemUpgrades R16, R17): the keys, the D-pad and the wheel take a
// weapon, the shots come from it and heat its own slot.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "ItemBuild/SlotHeatComponent.h"

namespace WeaponsFlowTest
{
	struct FState
	{
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<UInventoryComponent> Inventory;
		TWeakObjectPtr<UActiveWeaponComponent> Weapons;
		TWeakObjectPtr<UItemBuildComponent> Builds;
		TWeakObjectPtr<USlotHeatComponent> Heat;
		TWeakObjectPtr<UInventoryItem> Gun;
		int32 Centre = INDEX_NONE;
		int32 Right = INDEX_NONE;

		bool IsReady() const { return Centre != INDEX_NONE; }

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			const APlayerController* Controller = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
			Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
			Weapons = Pawn ? Pawn->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
			Builds = Pawn ? Pawn->FindComponentByClass<UItemBuildComponent>() : nullptr;
			Heat = Pawn ? Pawn->FindComponentByClass<USlotHeatComponent>() : nullptr;
			if (!Inventory.IsValid() || !Weapons.IsValid() || !Builds.IsValid() || !Heat.IsValid() || Weapons->GetActiveSlot() == INDEX_NONE)
			{
				return false;
			}
			Centre = Weapons->GetActiveSlot();
			Right = Weapons->GetWeaponSlots().Last();
			return true;
		}

		bool IsBodyPlayingMontage() const
		{
			const ACharacter* Player = Cast<ACharacter>(Heat.IsValid() ? Heat->GetOwner() : nullptr);
			const UAnimInstance* Anim = Player ? Player->GetMesh()->GetAnimInstance() : nullptr;
			return Anim && Anim->IsAnyMontagePlaying();
		}

		float GetLeftHandGrip() const
		{
			const ACharacter* Player = Cast<ACharacter>(Heat.IsValid() ? Heat->GetOwner() : nullptr);
			const UAnimInstance* Anim = Player ? Player->GetMesh()->GetAnimInstance() : nullptr;
			const FFloatProperty* Alpha = Anim ? FindFProperty<FFloatProperty>(Anim->GetClass(), TEXT("LeftHandGripAlpha")) : nullptr;
			return Alpha ? Alpha->GetPropertyValue_InContainer(Anim) : -1.f;
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			if (UGameViewportClient* Viewport = World.IsValid() ? World->GetGameViewport() : nullptr)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsFlowTest, "TypicalShooter.Weapons.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeaponsFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto Step = [State](TFunction<void()> Fn, const float Delay)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Fn = MoveTemp(Fn)]()
		{
			if (State->IsReady())
			{
				Fn();
			}
		}, Delay));
	};
	const auto Tap = [&Step, State](const FKey Key)
	{
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.1f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.05f);
	};
	// Taps Key and checks which weapon is in hand then.
	const auto Take = [this, &Step, &Tap, State](const FKey Key, const TCHAR* What, const bool bRight)
	{
		Tap(Key);
		Step([this, State, What, bRight]()
		{
			TestEqual(What, State->Weapons->GetActiveSlot(), bRight ? State->Right : State->Centre);
		}, 0.1f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player with a weapon in hand within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. Another weapon goes to the right slot.
	Step([this, State]()
	{
		State->Inventory->OpenArea(State->Right);
		const UInventoryItem* Pistol = State->Builds->GetSlotBuild(State->Centre)->GetBase();
		State->Gun = State->Inventory->AddItem(*Pistol->GetItemManifest(), State->Inventory->GetSlotLayout()->Slots[State->Right].Location);
		TestTrue(TEXT("The weapon lies in the right slot"), State->Gun.IsValid());
	}, 0.5f);

	// 2. Every way to take it.
	Take(InputTestKeys::Keyboard(TEXT("IA_Weapon3")), TEXT("3 takes the right weapon"), true);
	Take(InputTestKeys::Keyboard(TEXT("IA_Weapon1")), TEXT("1 finds no weapon on the left"), true);
	Take(InputTestKeys::Keyboard(TEXT("IA_Weapon2")), TEXT("2 takes the central one"), false);
	Take(InputTestKeys::Gamepad(TEXT("IA_Weapon3")), TEXT("The D-pad takes the right weapon"), true);
	Take(InputTestKeys::Gamepad(TEXT("IA_Weapon2")), TEXT("... and the central one"), false);
	Take(EKeys::MouseScrollDown, TEXT("The wheel goes to the next weapon"), true);
	Take(EKeys::MouseScrollUp, TEXT("... and back"), false);

	// 3. The weapon in hand fires and heats its own slot.
	Take(InputTestKeys::Keyboard(TEXT("IA_Weapon3")), TEXT("The right weapon is in hand"), true);
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestTrue(TEXT("The shot heats the right slot"), State->Heat->GetHeat(State->Right) > 0.f);
		TestEqual(TEXT("... and no other"), State->Heat->GetHeat(State->Centre), 0.f);
		State->Inventory->DestroyItem(State->Gun.Get());
		TestEqual(TEXT("Without it the built-in weapon is in hand"), State->Weapons->GetActiveSlot(), State->Centre);
	}, 0.1f);

	// 4. The held cooling key cools the weapon in hand and plays its animation; let go, it ends.
	Step([this, State]()
	{
		State->Heat->AddHeat(State->Centre, State->Builds->GetSlotBuild(State->Centre)->GetValues()->Get(ItemBuildTags::Item_Property_MaxHeat));
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_CoolWeapon")), IE_Pressed);
	}, 0.1f);
	Step([this, State]()
	{
		TestEqual(TEXT("R cools the weapon in hand"), State->Heat->GetActivelyCooledSlot(), State->Centre);
		TestTrue(TEXT("... the body shows it"), State->IsBodyPlayingMontage());
		TestEqual(TEXT("... with the left hand off the weapon"), State->GetLeftHandGrip(), 0.f, 0.01f);
		if (FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("WeaponsFlow_Cooling"), true, false);
		}
	}, 0.6f);
	Step([State]()
	{
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_CoolWeapon")), IE_Released);
	}, 0.1f);
	Step([this, State]()
	{
		TestEqual(TEXT("Let go, it ends"), State->Heat->GetActivelyCooledSlot(), static_cast<int32>(INDEX_NONE));
		TestFalse(TEXT("... with its animation"), State->IsBodyPlayingMontage());
		TestEqual(TEXT("... and the hand is back"), State->GetLeftHandGrip(), 1.f, 0.01f);
	}, 0.5f);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
