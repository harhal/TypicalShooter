#include "PowerGrid/PowerSourceRefillComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "Net/UnrealNetwork.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/PowerSourceResource.h"
#include "Shooting/HealthAttributeSet.h"
#include "TimerManager.h"

UPowerSourceRefillComponent::UPowerSourceRefillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPowerSourceRefillComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPowerSourceRefillComponent, Refills);
}

bool UPowerSourceRefillComponent::IsRefilling(const UInventoryItem* Item) const
{
	return FindRefill(Item) != nullptr;
}

const FPowerSourceRefill* UPowerSourceRefillComponent::FindRefill(const UInventoryItem* Item) const
{
	return Item ? Refills.FindByPredicate([Item](const FPowerSourceRefill& Refill) { return Refill.Item == Item; }) : nullptr;
}

bool UPowerSourceRefillComponent::IsWaiting(const UInventoryItem* Item) const
{
	const UInventoryComponent* InventoryPtr = Inventory.Get();
	return InventoryPtr && NeedsRefill(Item) && InventoryPtr->GetItemLocation(Item).IsSet();
}

double UPowerSourceRefillComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UPowerSourceRefillComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UInventoryComponent* InventoryPtr = Owner ? Owner->FindComponentByClass<UInventoryComponent>() : nullptr;
	Inventory = InventoryPtr;
	if (!InventoryPtr || !Owner->HasAuthority())
	{
		return; // clients only read the replicated refills
	}
	AddedHandle = InventoryPtr->GetItemAddedDelegate().AddUObject(this, &ThisClass::HandleItemAdded);
	RemovedHandle = InventoryPtr->GetItemRemovedDelegate().AddUObject(this, &ThisClass::HandleItemRemoved);
	StateChangedHandle = InventoryPtr->GetItemStateChangedDelegate().AddUObject(this, &ThisClass::HandleItemStateChanged);
	if (UAbilitySystemComponent* AscPtr = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner))
	{
		Asc = AscPtr;
		HealthChangedHandle = AscPtr->GetGameplayAttributeValueChangeDelegate(UHealthAttributeSet::GetHealthAttribute())
			.AddUObject(this, &ThisClass::HandleHealthChanged);
	}
	StartPendingRefills();
}

void UPowerSourceRefillComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UInventoryComponent* InventoryPtr = Inventory.Get())
	{
		InventoryPtr->GetItemAddedDelegate().Remove(AddedHandle);
		InventoryPtr->GetItemRemovedDelegate().Remove(RemovedHandle);
		InventoryPtr->GetItemStateChangedDelegate().Remove(StateChangedHandle);
	}
	if (UAbilitySystemComponent* AscPtr = Asc.Get())
	{
		AscPtr->GetGameplayAttributeValueChangeDelegate(UHealthAttributeSet::GetHealthAttribute()).Remove(HealthChangedHandle);
	}
	// Also reached from BeginDestroy, when the world may already be gone.
	if (const UWorld* World = GetWorld())
	{
		for (TPair<TObjectKey<UInventoryItem>, FTimerHandle>& Timer : RefillTimers)
		{
			World->GetTimerManager().ClearTimer(Timer.Value);
		}
	}
	RefillTimers.Reset();
	Refills.Reset();
	Super::EndPlay(EndPlayReason);
}

void UPowerSourceRefillComponent::HandleItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location)
{
	StartPendingRefills();
}

void UPowerSourceRefillComponent::HandleItemRemoved(const UInventoryItem* Item)
{
	// The resource already taken is lost; the source keeps its (empty) charges (R5).
	CancelRefill(Item);
	StartPendingRefills();
}

void UPowerSourceRefillComponent::HandleItemStateChanged(UInventoryComponent* InInventory, UInventoryItem* Item)
{
	StartPendingRefills();
}

void UPowerSourceRefillComponent::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	StartPendingRefills();
}

void UPowerSourceRefillComponent::StartPendingRefills()
{
	const UInventoryComponent* InventoryPtr = Inventory.Get();
	if (!InventoryPtr || bStartingRefills)
	{
		return;
	}
	TGuardValue<bool> Guard(bStartingRefills, true);
	// Copied first: taking a resource may change the inventory (batteries, souls).
	TArray<TWeakObjectPtr<UInventoryItem>> Items;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : InventoryPtr->GetPlacedItems())
	{
		Items.Add(Placed.Key);
	}
	for (const TWeakObjectPtr<UInventoryItem>& Item : Items)
	{
		if (UInventoryItem* Source = Item.Get(); Source && NeedsRefill(Source))
		{
			TryStartRefill(*Source);
		}
	}
}

bool UPowerSourceRefillComponent::TryStartRefill(UInventoryItem& Item)
{
	const FPowerSourceParams* Source = PowerSourceCharge::FindChargedSource(&Item);
	UInventoryComponent* InventoryPtr = Inventory.Get();
	if (!Source || !InventoryPtr || !GetWorld() || !PowerSourceResource::TryTake(*Source, Asc.Get(), *InventoryPtr))
	{
		return false;
	}
	Refills.Add({ &Item, GetServerTime() + Source->RefillTime, Source->RefillTime });
	FTimerHandle& Timer = RefillTimers.Add(&Item);
	const FTimerDelegate Finish = FTimerDelegate::CreateUObject(this, &ThisClass::FinishRefill, TWeakObjectPtr<UInventoryItem>(&Item));
	if (Source->RefillTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(Timer, Finish, Source->RefillTime, false);
	}
	else
	{
		Timer = GetWorld()->GetTimerManager().SetTimerForNextTick(Finish);
	}
	RefillsChangedDelegate.Broadcast();
	return true;
}

void UPowerSourceRefillComponent::FinishRefill(const TWeakObjectPtr<UInventoryItem> Item)
{
	UInventoryItem* Source = Item.Get();
	RefillTimers.Remove(Source);
	const bool bRemoved = RemoveRefill(Source);
	if (const FPowerSourceParams* Params = PowerSourceCharge::FindChargedSource(Source))
	{
		Source->SetCharge(Params->Capacity);
	}
	if (bRemoved)
	{
		RefillsChangedDelegate.Broadcast();
	}
}

void UPowerSourceRefillComponent::CancelRefill(const UInventoryItem* Item)
{
	FTimerHandle Timer;
	const UWorld* World = GetWorld();
	if (RefillTimers.RemoveAndCopyValue(Item, Timer) && World)
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	if (RemoveRefill(Item))
	{
		RefillsChangedDelegate.Broadcast();
	}
}

bool UPowerSourceRefillComponent::RemoveRefill(const UInventoryItem* Item)
{
	// Entries of items gone meanwhile go too.
	return Refills.RemoveAll([Item](const FPowerSourceRefill& Refill) { return !Refill.Item || Refill.Item == Item; }) > 0;
}

bool UPowerSourceRefillComponent::NeedsRefill(const UInventoryItem* Item) const
{
	const FPowerSourceParams* Source = PowerSourceCharge::FindChargedSource(Item);
	return Source && Source->Refill != EPowerSourceRefill::None && Item->GetCharge() <= 0 && !IsRefilling(Item);
}

void UPowerSourceRefillComponent::OnRep_Refills()
{
	RefillsChangedDelegate.Broadcast();
}
