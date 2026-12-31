// Personal loot over the network (LootGeneration R16), PIE as a listen server with one client: both open the same container,
// the client is told only of its own items, sees them on the screen and takes them; the host's stay.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelReward.h"
#include "PersonalContents.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UObject/UObjectIterator.h"

namespace LootPersonalContentsFlowTest
{
	/** Tells the reward from the containers of the map. */
	constexpr int32 RewardRarity = 2;

	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		double WaitStarted = 0.0;
		bool bFailed = false;
		int32 NumRolled = 0;
		int32 NumCarried = 0;

		/** The local player of the host or of the client, in its own world. */
		static ATypicalShooterPlayerController* Local(const ENetMode NetMode)
		{
			const UWorld* World = NetPIETest::FindWorld(NetMode);
			ATypicalShooterPlayerController* Player = World ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			return Player && Player->GetPawn() ? Player : nullptr;
		}

		/** The client's player as the server has it. */
		static ATypicalShooterPlayerController* Remote()
		{
			UWorld* World = NetPIETest::FindWorld(NM_ListenServer);
			for (ATypicalShooterPlayerController* Player : TActorRange<ATypicalShooterPlayerController>(World))
			{
				if (!Player->IsLocalController() && Player->GetPawn())
				{
					return Player;
				}
			}
			return nullptr;
		}

		static AItemsContainer* LootContainer(const ENetMode NetMode)
		{
			for (AItemsContainer* Container : TActorRange<AItemsContainer>(NetPIETest::FindWorld(NetMode)))
			{
				if (Container->LootRarity == RewardRarity)
				{
					return Container;
				}
			}
			return nullptr;
		}

		/** Server: a reward appears during the game, as after a fight. */
		static AItemsContainer* SpawnReward()
		{
			APawn* Host = Local(NM_ListenServer)->GetPawn();
			FLevelRewardSettings Settings;
			Settings.ContainerClass = TSoftClassPtr<AItemsContainer>(FSoftObjectPath(TEXT("/Game/Items/Blueprints/Common/Common/Common/BP_Container_Weapons.BP_Container_Weapons_C")));
			Settings.Rarity = RewardRarity;
			Settings.Seed = 7;
			return LevelRewards::SpawnContainer(*Host, FTransform(Host->GetActorLocation() + FVector(0.f, 0.f, 1000.f)), Settings);
		}

		static UInventoryComponent* ServerContents(const APlayerController* Player) { return LootContainer(NM_ListenServer)->GetInventoryFor(Player); }
		static UInventoryComponent* ClientContents() { return LootContainer(NM_Client)->GetInventoryFor(Local(NM_Client)); }

		static int32 CountContents(const ENetMode NetMode)
		{
			int32 Count = 0;
			for (TActorIterator<APersonalContents> It(NetPIETest::FindWorld(NetMode)); It; ++It)
			{
				++Count;
			}
			return Count;
		}

		static int32 ShownItems()
		{
			for (const UInventoryGridWidget* Grid : TObjectRange<UInventoryGridWidget>())
			{
				if (Grid->bShowOpenedContainer && Grid->GetWorld() == NetPIETest::FindWorld(NM_Client) && Grid->GetSlateGrid().IsValid())
				{
					return Grid->GetNumDisplayedItems();
				}
			}
			return INDEX_NONE;
		}

		static int32 CarriedItems(const APlayerController* Player) { return Player->GetPawn()->FindComponentByClass<UInventoryComponent>()->GetNumItems(); }

		static void PutAtContainer(const APlayerController* Player, const float Side)
		{
			Player->GetPawn()->TeleportTo(LootContainer(NM_ListenServer)->GetActorLocation() + FVector(Side, 0.f, 100.f), FRotator::ZeroRotator, false, true);
		}

		/** E of the inventory screen: interacts while nothing is open. True once the loot container opened. */
		static bool OpensContainer(const ENetMode NetMode)
		{
			ATypicalShooterPlayerController* Player = Local(NetMode);
			if (!Player->GetOpenedItemsContainer())
			{
				Player->QuickTransferDisplayedItem();
			}
			return Player->GetOpenedItemsContainer() == LootContainer(NetMode);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootPersonalContentsFlowTest, "TypicalShooter.Loot.Container.PersonalFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLootPersonalContentsFlowTest::RunTest(const FString& Parameters)
{
	using namespace LootPersonalContentsFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();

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
	WaitFor(TEXT("both players have a pawn"), []() { return FState::Local(NM_ListenServer) && FState::Local(NM_Client) && FState::Remote(); });
	Do([this]() { TestNotNull(TEXT("A reward appears"), FState::SpawnReward()); });
	WaitFor(TEXT("the client sees the reward"), []() { return FState::LootContainer(NM_Client) != nullptr; });
	Do([this]()
	{
		TestEqual(TEXT("Nothing is rolled before anyone opens it"), FState::CountContents(NM_ListenServer), 0);
		FState::PutAtContainer(FState::Local(NM_ListenServer), -60.f);
		FState::PutAtContainer(FState::Remote(), 60.f);
	});
	WaitFor(TEXT("the host opens the container"), []() { return FState::OpensContainer(NM_ListenServer); });
	WaitFor(TEXT("the client opens it"), []() { return FState::OpensContainer(NM_Client); });
	WaitFor(TEXT("the client's items arrive and are on its screen"), []()
	{
		const UInventoryComponent* Rolled = FState::ServerContents(FState::Remote());
		const UInventoryComponent* Arrived = FState::ClientContents();
		return Rolled && Arrived && Rolled->GetNumItems() > 0 && Arrived->GetNumItems() == Rolled->GetNumItems() && FState::ShownItems() == Rolled->GetNumItems();
	});
	Do([this, State]()
	{
		TestEqual(TEXT("The server has two sets"), FState::CountContents(NM_ListenServer), 2);
		TestEqual(TEXT("The client is told only of its own"), FState::CountContents(NM_Client), 1);
		State->NumRolled = FState::ServerContents(FState::Local(NM_ListenServer))->GetNumItems();
		TestTrue(TEXT("The host has items of its own"), State->NumRolled > 0);
		State->NumCarried = FState::CarriedItems(FState::Remote());
		FState::Local(NM_Client)->TakeAllFromOpenedContainer();
	});
	WaitFor(TEXT("the client takes its items"), [State]()
	{
		return FState::CarriedItems(FState::Remote()) > State->NumCarried
			&& FState::ShownItems() == FState::ServerContents(FState::Remote())->GetNumItems()
			&& FState::CarriedItems(FState::Local(NM_Client)) == FState::CarriedItems(FState::Remote());
	});
	Do([this, State]()
	{
		TestEqual(TEXT("The host's items stay"), FState::ServerContents(FState::Local(NM_ListenServer))->GetNumItems(), State->NumRolled);
	});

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
