#include "NeoPlasma/PlasmedOutageComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "ItemBuild/CellOutage.h"
#include "NeoPlasma/NeoPlasmaSettings.h"
#include "NeoPlasma/NeoPlasmaTags.h"

UPlasmedOutageComponent::UPlasmedOutageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPlasmedOutageComponent::BeginPlay()
{
	Super::BeginPlay();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (Asc && GetOwner()->HasAuthority())
	{
		Asc->RegisterGameplayTagEvent(NeoPlasmaTags::State_Plasmed).AddUObject(this, &ThisClass::HandleStatus);
	}
}

void UPlasmedOutageComponent::HandleStatus(const FGameplayTag Tag, const int32 Count)
{
	if (UInventoryComponent* Inventory = UInventoryComponent::FindInventory(GetOwner()))
	{
		const FRandomStream Stream(FMath::Rand());
		Inventory->SetDisabledCells(Count > 0
			? CellOutage::PickSpot(Inventory->GetGridRadius(), UNeoPlasmaSettings::Get().PlasmedOutageRadius, Stream)
			: TArray<FHhAxialCoord>());
	}
}
