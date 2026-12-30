#include "Meta/SlotLevelsComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "Meta/MetaProgressSubsystem.h"

#if !UE_BUILD_SHIPPING
namespace SlotLevelsConsole
{
	USlotLevelsComponent* Find(const UWorld* World)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		return Player ? USlotLevelsComponent::Find(Player->GetPawn()) : nullptr;
	}

	void Upgrade(const TArray<FString>& Args, UWorld* World)
	{
		USlotLevelsComponent* Levels = Find(World);
		if (Levels && !Args.IsEmpty() && Args[0].IsNumeric())
		{
			Levels->RequestUpgrade(FCString::Atoi(*Args[0]));
		}
	}

	void Reset(UWorld* World)
	{
		if (USlotLevelsComponent* Levels = Find(World))
		{
			Levels->RequestReset();
		}
		else if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(World))
		{
			Progress->ClearSlotLevels(); // without a pawn
		}
	}

	FAutoConsoleCommandWithWorldAndArgs UpgradeCommand(TEXT("TypicalShooter.Inventory.UpgradeSlot"),
		TEXT("<slot index> Raises the base power of an inventory slot by one level, in the save and in the current run"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Upgrade));

	FAutoConsoleCommandWithWorld ResetCommand(TEXT("TypicalShooter.Inventory.ResetSlots"),
		TEXT("Forgets the upgrades of the slots' base power, in the save and in the current run"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&Reset));
}
#endif

USlotLevelsComponent::USlotLevelsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

USlotLevelsComponent* USlotLevelsComponent::Find(const AActor* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<USlotLevelsComponent>() : nullptr;
}

void USlotLevelsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (APawn* Pawn = GetOwner<APawn>())
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &USlotLevelsComponent::HandleControllerChanged);
		SendSaved(); // the player may already be here: on a client the controller can arrive before BeginPlay
	}
}

void USlotLevelsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = GetOwner<APawn>())
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &USlotLevelsComponent::HandleControllerChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void USlotLevelsComponent::SendSaved()
{
	const APawn* Pawn = GetOwner<APawn>();
	const APlayerController* Player = Pawn ? Pawn->GetController<APlayerController>() : nullptr;
	const UMetaProgressSubsystem* Progress = Player && Player->IsLocalController() ? UMetaProgressSubsystem::Get(this) : nullptr;
	if (Progress && !Progress->GetSlotLevels().IsEmpty())
	{
		ServerSetLevels(Progress->GetSlotLevels());
	}
}

void USlotLevelsComponent::RequestUpgrade(const int32 Slot)
{
	ServerUpgrade(Slot);
}

void USlotLevelsComponent::RequestReset()
{
	if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(this))
	{
		Progress->ClearSlotLevels();
	}
	ServerSetLevels({});
}

void USlotLevelsComponent::ServerSetLevels_Implementation(const TArray<int32>& Levels)
{
	if (UItemBuildComponent* Builds = GetBuilds())
	{
		Builds->SetSlotLevels(Levels);
	}
}

void USlotLevelsComponent::ServerUpgrade_Implementation(const int32 Slot)
{
	UItemBuildComponent* Builds = GetBuilds();
	if (Builds && Builds->UpgradeSlot(Slot))
	{
		ClientSaveLevel(Slot, Builds->GetSlotLevel(Slot));
	}
}

void USlotLevelsComponent::ClientSaveLevel_Implementation(const int32 Slot, const int32 Level)
{
	if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(this))
	{
		Progress->SetSlotLevel(Slot, Level);
	}
}

UItemBuildComponent* USlotLevelsComponent::GetBuilds() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr;
}
