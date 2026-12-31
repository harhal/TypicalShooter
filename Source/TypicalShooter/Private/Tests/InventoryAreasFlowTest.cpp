// Inventory areas over the network (ItemUpgrades R27 - R28a), PIE as a listen server with one client: a player joins with the
// areas saved on its machine, the debug button opens one more on the server and saves it, the console command closes them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/StoryTestFixture.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"
#include "UI/Slate/InventoryAreaButtons.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "UObject/UObjectIterator.h"

namespace InventoryAreasFlowTest
{
	constexpr int32 SavedArea = 5;
	constexpr int32 PressedArea = 1;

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

		static bool IsOpen(const UInventoryComponent* Inventory, const int32 Area) { return Inventory && Inventory->IsAreaOpen(Area); }

		static TSharedPtr<SInventoryAreaButtons> ClientButtons()
		{
			for (const UInventoryScreenWidget* Screen : TObjectRange<UInventoryScreenWidget>())
			{
				if (Screen->GetWorld() == NetPIETest::FindWorld(NM_Client) && Screen->GetAreaButtons().IsValid())
				{
					return Screen->GetAreaButtons();
				}
			}
			return nullptr;
		}

		static void CloseAreasOnClient()
		{
			IConsoleObject* Command = IConsoleManager::Get().FindConsoleObject(TEXT("TypicalShooter.Inventory.CloseAreas"));
			if (Command && Command->AsCommand())
			{
				Command->AsCommand()->Execute({}, NetPIETest::FindWorld(NM_Client), *GLog);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryAreasFlowTest, "TypicalShooter.Inventory.AreasFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FInventoryAreasFlowTest::RunTest(const FString& Parameters)
{
	using namespace InventoryAreasFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	StoryTest::UseSave({});
	StoryTest::LoadProgress()->AddInventoryArea(SavedArea);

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
	WaitFor(TEXT("the host starts with its saved area"), []() { return FState::IsOpen(FState::ServerInventory(true), SavedArea); });
	WaitFor(TEXT("the server opens the client's saved area"), []() { return FState::IsOpen(FState::ServerInventory(false), SavedArea); });
	WaitFor(TEXT("the client sees it open"), []() { return FState::IsOpen(FState::ClientInventory(), SavedArea) && FState::ClientButtons().IsValid(); });
	Do([this]()
	{
		TestFalse(TEXT("The other areas are closed"), FState::IsOpen(FState::ServerInventory(false), PressedArea));
		TestTrue(TEXT("... and have a button"), FState::ClientButtons()->GetAreas().Contains(PressedArea));
		FState::ClientButtons()->Press(PressedArea);
	});
	WaitFor(TEXT("the client's button opens the area on the server"), []() { return FState::IsOpen(FState::ServerInventory(false), PressedArea); });
	WaitFor(TEXT("the area is saved on the client's machine"), []()
	{
		return StoryTest::LoadProgress()->GetInventoryAreas() == TArray<int32>({ SavedArea, PressedArea });
	});
	Do([this]()
	{
		TestFalse(TEXT("The host's inventory is its own"), FState::IsOpen(FState::ServerInventory(true), PressedArea));
		FState::CloseAreasOnClient();
	});
	WaitFor(TEXT("the console command closes the areas"), []()
	{
		return !FState::IsOpen(FState::ServerInventory(false), SavedArea) && !FState::IsOpen(FState::ServerInventory(false), PressedArea);
	});
	Do([this]()
	{
		const UInventoryComponent* Inventory = FState::ServerInventory(false);
		for (const int32 Area : Inventory->GetSlotLayout()->GetStartingAreas())
		{
			TestTrue(TEXT("The starting areas stay open"), Inventory->IsAreaOpen(Area));
		}
		TestTrue(TEXT("Nothing is saved any more"), StoryTest::LoadProgress()->GetInventoryAreas().IsEmpty());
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
