// Levels of the inventory slots over the network (ItemUpgrades R46), PIE as a listen server with one client: a player joins with
// the levels saved on its machine, an upgrade is made on the server and saved, the console command resets them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InventoryComponent.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/StoryTestFixture.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"

namespace InventorySlotLevelsFlowTest
{
	/** The central weapon slot. */
	constexpr int32 Slot = 0;

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		double WaitStarted = 0.0;
		bool bFailed = false;

		static APawn* ClientPawn()
		{
			const UWorld* World = NetPIETest::FindWorld(NM_Client);
			const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
			return Controller ? Controller->GetPawn() : nullptr;
		}

		/** The host's own pawn or the client's one, as the server has them. */
		static UInventoryComponent* ServerInventory(const bool bHost)
		{
			UWorld* World = NetPIETest::FindWorld(NM_ListenServer);
			if (World)
			{
				for (const ATypicalShooterCharacter* Pawn : TActorRange<ATypicalShooterCharacter>(World))
				{
					if (Pawn->GetController() && Pawn->IsLocallyControlled() == bHost)
					{
						return Pawn->FindComponentByClass<UInventoryComponent>();
					}
				}
			}
			return nullptr;
		}

		static UInventoryComponent* ClientInventory()
		{
			const APawn* Pawn = ClientPawn();
			return Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
		}

		static int32 LevelOf(const UInventoryComponent* Inventory)
		{
			const UItemBuildComponent* Builds = Inventory ? Inventory->GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr;
			return Builds ? Builds->GetSlotLevel(Slot) : INDEX_NONE;
		}

		static void ExecuteOnClient(const TCHAR* Name, const TArray<FString>& Args)
		{
			IConsoleObject* Command = IConsoleManager::Get().FindConsoleObject(Name);
			if (Command && Command->AsCommand())
			{
				Command->AsCommand()->Execute(Args, NetPIETest::FindWorld(NM_Client), *GLog);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventorySlotLevelsFlowTest, "TypicalShooter.Inventory.SlotLevelsFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FInventorySlotLevelsFlowTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotLevelsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	StoryTest::UseSave({});
	StoryTest::LoadProgress()->SetSlotLevel(Slot, 1);

	const auto WaitFor = [this, State](const FString& What, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, What, Condition]()
		{
			const double Now = FPlatformTime::Seconds();
			State->WaitStarted = State->WaitStarted == 0.0 ? Now : State->WaitStarted;
			const bool bDone = State->bFailed || Condition();
			if (!bDone && Now - State->WaitStarted < 20.0)
			{
				return false;
			}
			if (!bDone)
			{
				State->bFailed = true;
				AddError(FString::Printf(TEXT("Not within 20 s: %s"), *What));
			}
			State->WaitStarted = 0.0;
			return true;
		}));
	};
	const auto Do = [State](TFunction<void()> Action)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Action]()
		{
			if (!State->bFailed)
			{
				Action();
			}
			return true;
		}));
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	WaitFor(TEXT("the host starts with its saved level"), []() { return FState::LevelOf(FState::ServerInventory(true)) == 1; });
	WaitFor(TEXT("the server knows the client's saved level"), []() { return FState::LevelOf(FState::ServerInventory(false)) == 1; });
	WaitFor(TEXT("the client sees it"), []() { return FState::LevelOf(FState::ClientInventory()) == 1; });
	Do([]() { FState::ExecuteOnClient(TEXT("TypicalShooter.Inventory.UpgradeSlot"), { TEXT("0") }); });
	WaitFor(TEXT("the client's slot is upgraded everywhere"), []()
	{
		return FState::LevelOf(FState::ServerInventory(false)) == 2 && FState::LevelOf(FState::ClientInventory()) == 2;
	});
	WaitFor(TEXT("the level is saved on the client's machine"), []() { return StoryTest::LoadProgress()->GetSlotLevels() == TArray<int32>({ 2 }); });
	Do([this]()
	{
		TestEqual(TEXT("The host's slots are its own"), FState::LevelOf(FState::ServerInventory(true)), 1);
		FState::ExecuteOnClient(TEXT("TypicalShooter.Inventory.ResetSlots"), {});
	});
	WaitFor(TEXT("the console command resets the levels"), []()
	{
		return FState::LevelOf(FState::ServerInventory(false)) == 0 && FState::LevelOf(FState::ClientInventory()) == 0;
	});
	Do([this]()
	{
		TestTrue(TEXT("Nothing is saved any more"), StoryTest::LoadProgress()->GetSlotLevels().IsEmpty());
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		StoryTest::RestoreSave();
		return true;
	}));
	return true;
}

#endif
