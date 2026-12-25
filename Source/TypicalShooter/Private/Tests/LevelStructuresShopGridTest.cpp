// A shop offer (a C++ AItemsContainer, not BP_ItemsContainer) opened with E shows its grid with the caption in the
// inventory screen (Docs/Features/LevelStructures.md, D1): the container grid follows the controller's opened container.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UObject/UObjectIterator.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"
#include "TileTestContent.h"

namespace LevelStructuresShopGridTest
{
	struct FState
	{
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<ALevelShopOffer> Offer;
		double WaitStarted = 0.0;

		bool TryResolve()
		{
			UWorld* World = PIETestWorld::FindAuthority();
			Controller = World ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			return Controller.IsValid() && Controller->GetPawn();
		}
		/** Within the interaction reach (UInteractionComponent::TraceDistance, 100 cm). */
		void SpawnOfferInFront()
		{
			const APawn* Pawn = Controller->GetPawn();
			const FVector Forward = Pawn->GetActorForwardVector().GetSafeNormal2D();
			const FTransform Transform(FRotator::ZeroRotator, Pawn->GetActorLocation() + Forward * 60.f);
			ALevelShopOffer* Spawned = Controller->GetWorld()->SpawnActorDeferred<ALevelShopOffer>(TileTestContent::GetSlotPrefab(ELevelSlotKind::ShopOffer), Transform);
			Spawned->SetOffer(GameItems::MakeSoul(), {});
			Spawned->FinishSpawning(Transform);
			Offer = Spawned;
		}
		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			UGameViewportClient* ViewportClient = Controller->GetWorld()->GetGameViewport();
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
		}
		/** The HUD's container grid: the grid of this world that is not the pawn's inventory and has a presenter. */
		const UInventoryGridWidget* FindContainerGrid() const
		{
			for (TObjectIterator<UInventoryGridWidget> It; It; ++It)
			{
				if (!It->bShowOwningPawnInventory && It->GetWorld() == Controller->GetWorld() && It->GetSlateGrid().IsValid() && It->GetPresenter())
				{
					return *It;
				}
			}
			return nullptr;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelStructuresShopGridTest, "TypicalShooter.LevelStructures.ShopGrid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLevelStructuresShopGridTest::RunTest(const FString& Parameters)
{
	using namespace LevelStructuresShopGridTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->SpawnOfferInFront();
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("PIE did not provide a local player controller with a pawn within 20 s."));
			return true;
		}
		return false;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (State->Controller.IsValid())
		{
			State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Pressed);
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (State->Controller.IsValid())
		{
			State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Released);
		}
	}, 0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (!State->Controller.IsValid() || !State->Offer.IsValid())
		{
			return;
		}
		TestTrue(TEXT("E opens the shop offer"), State->Controller->GetOpenedItemsContainer() == State->Offer.Get());
		const UInventoryGridWidget* Grid = State->FindContainerGrid();
		if (TestNotNull(TEXT("the container grid shows a container"), Grid))
		{
			TestEqual(TEXT("the container grid shows the offer's caption"), Grid->GetSlateGrid()->GetCaption().Title.ToString(),
				State->Offer->GetCaption().Title.ToString());
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
