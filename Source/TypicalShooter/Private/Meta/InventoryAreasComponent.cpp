#include "Meta/InventoryAreasComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Meta/MetaProgressSubsystem.h"

#if !UE_BUILD_SHIPPING
namespace InventoryAreasConsole
{
	void CloseAreas(UWorld* World)
	{
		if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(World))
		{
			Progress->ClearInventoryAreas(); // also without a pawn
		}
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (UInventoryAreasComponent* Areas = Player ? UInventoryAreasComponent::Find(Player->GetPawn()) : nullptr)
		{
			Areas->RequestCloseAll();
		}
	}

	FAutoConsoleCommandWithWorld CloseCommand(TEXT("TypicalShooter.Inventory.CloseAreas"),
		TEXT("Forgets the opened inventory areas: only the starting ones stay open, in the save and in the current run"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&CloseAreas));
}
#endif

UInventoryAreasComponent::UInventoryAreasComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UInventoryAreasComponent* UInventoryAreasComponent::Find(const AActor* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<UInventoryAreasComponent>() : nullptr;
}

void UInventoryAreasComponent::BeginPlay()
{
	Super::BeginPlay();
	if (APawn* Pawn = GetOwner<APawn>())
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UInventoryAreasComponent::HandleControllerChanged);
		OpenSaved(); // the player may already be here: on a client the controller can arrive before BeginPlay
	}
}

void UInventoryAreasComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = GetOwner<APawn>())
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UInventoryAreasComponent::HandleControllerChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void UInventoryAreasComponent::HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	OpenSaved();
}

void UInventoryAreasComponent::OpenSaved()
{
	const APawn* Pawn = GetOwner<APawn>();
	const APlayerController* Player = Pawn ? Pawn->GetController<APlayerController>() : nullptr;
	const UMetaProgressSubsystem* Progress = Player && Player->IsLocalController() ? UMetaProgressSubsystem::Get(this) : nullptr;
	if (Progress && !Progress->GetInventoryAreas().IsEmpty())
	{
		ServerOpenSaved(Progress->GetInventoryAreas());
	}
}

void UInventoryAreasComponent::RequestOpen(const int32 Area)
{
	ServerOpen(Area);
}

void UInventoryAreasComponent::RequestCloseAll()
{
	if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(this))
	{
		Progress->ClearInventoryAreas();
	}
	ServerCloseAll();
}

void UInventoryAreasComponent::ServerOpenSaved_Implementation(const TArray<int32>& Areas)
{
	if (UInventoryComponent* Inventory = GetInventory())
	{
		for (const int32 Area : Areas)
		{
			Inventory->OpenArea(Area);
		}
	}
}

void UInventoryAreasComponent::ServerOpen_Implementation(const int32 Area)
{
	UInventoryComponent* Inventory = GetInventory();
	if (Inventory && Inventory->OpenArea(Area))
	{
		ClientSaveArea(Area);
	}
}

void UInventoryAreasComponent::ServerCloseAll_Implementation()
{
	UInventoryComponent* Inventory = GetInventory();
	if (const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr)
	{
		Inventory->SetSlots(Layout, Layout->GetStartingAreas());
	}
}

void UInventoryAreasComponent::ClientSaveArea_Implementation(const int32 Area)
{
	if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(this))
	{
		Progress->AddInventoryArea(Area);
	}
}

UInventoryComponent* UInventoryAreasComponent::GetInventory() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr;
}
