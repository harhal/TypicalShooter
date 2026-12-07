#include "PowerGrid/PowerSourcesStatusComponent.h"

#include "InventoryComponent.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerSourceRefillComponent.h"

UPowerSourcesStatusComponent::UPowerSourcesStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<FPowerSourceStatus> UPowerSourcesStatusComponent::GetHudPowerSources() const
{
	const AActor* Owner = GetOwner();
	const UInventoryComponent* Inventory = Owner ? Owner->FindComponentByClass<UInventoryComponent>() : nullptr;
	const UPowerSourceRefillComponent* RefillPtr = Owner ? Owner->FindComponentByClass<UPowerSourceRefillComponent>() : nullptr;
	return Inventory ? PowerSourceStatus::Build(*Inventory, RefillPtr) : TArray<FPowerSourceStatus>();
}

void UPowerSourcesStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	const AActor* Owner = GetOwner();
	Grid = Owner->FindComponentByClass<UPowerGridComponent>();
	Refill = Owner->FindComponentByClass<UPowerSourceRefillComponent>();
	if (Grid.IsValid())
	{
		// The grid re-solves on every layout and item state change, charges included, on the server and on clients.
		Grid->GetPowerGridChangedDelegate().AddUObject(this, &UPowerSourcesStatusComponent::HandleGridChanged);
	}
	if (Refill.IsValid())
	{
		Refill->GetRefillsChangedDelegate().AddUObject(this, &UPowerSourcesStatusComponent::HandleRefillsChanged);
	}
}

void UPowerSourcesStatusComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Grid.IsValid())
	{
		Grid->GetPowerGridChangedDelegate().RemoveAll(this);
	}
	if (Refill.IsValid())
	{
		Refill->GetRefillsChangedDelegate().RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UPowerSourcesStatusComponent::HandleGridChanged(UPowerGridComponent* InGrid)
{
	ChangedDelegate.Broadcast();
}

void UPowerSourcesStatusComponent::HandleRefillsChanged()
{
	ChangedDelegate.Broadcast();
}
