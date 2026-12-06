#include "PowerGrid/PowerSourceRefillComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/PowerSourceResource.h"
#include "Shooting/HealthAttributeSet.h"
#include "TimerManager.h"

UPowerSourceRefillComponent::UPowerSourceRefillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UPowerSourceRefillComponent::IsRefilling(const UInventoryItem* Item) const
{
	return Refills.Contains(Item);
}

bool UPowerSourceRefillComponent::IsWaiting(const UInventoryItem* Item) const
{
	const UInventoryComponent* InventoryPtr = Inventory.Get();
	return InventoryPtr && NeedsRefill(Item) && InventoryPtr->GetItemLocation(Item).IsSet();
}

void UPowerSourceRefillComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UInventoryComponent* InventoryPtr = Owner ? Owner->FindComponentByClass<UInventoryComponent>() : nullptr;
	if (!InventoryPtr || !Owner->HasAuthority())
	{
		return;
	}
	Inventory = InventoryPtr;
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
		for (TPair<TObjectKey<UInventoryItem>, FTimerHandle>& Refill : Refills)
		{
			World->GetTimerManager().ClearTimer(Refill.Value);
		}
	}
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
	FTimerHandle& Timer = Refills.Add(&Item);
	const FTimerDelegate Finish = FTimerDelegate::CreateUObject(this, &ThisClass::FinishRefill, TWeakObjectPtr<UInventoryItem>(&Item));
	if (Source->RefillTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(Timer, Finish, Source->RefillTime, false);
	}
	else
	{
		Timer = GetWorld()->GetTimerManager().SetTimerForNextTick(Finish);
	}
	return true;
}

void UPowerSourceRefillComponent::FinishRefill(const TWeakObjectPtr<UInventoryItem> Item)
{
	UInventoryItem* Source = Item.Get();
	Refills.Remove(Source);
	if (const FPowerSourceParams* Params = PowerSourceCharge::FindChargedSource(Source))
	{
		Source->SetCharge(Params->Capacity);
	}
}

void UPowerSourceRefillComponent::CancelRefill(const UInventoryItem* Item)
{
	FTimerHandle Timer;
	const UWorld* World = GetWorld();
	if (Refills.RemoveAndCopyValue(Item, Timer) && World)
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
}

bool UPowerSourceRefillComponent::NeedsRefill(const UInventoryItem* Item) const
{
	const FPowerSourceParams* Source = PowerSourceCharge::FindChargedSource(Item);
	return Source && Source->Refill != EPowerSourceRefill::None && Item->GetCharge() <= 0 && !IsRefilling(Item);
}
