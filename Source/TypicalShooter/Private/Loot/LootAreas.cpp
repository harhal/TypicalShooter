#include "Loot/LootAreas.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildSettings.h"

FGameplayTagContainer LootAreas::GetClosedRoles(const TConstArrayView<const UInventoryComponent*> Inventories)
{
	TOptional<FGameplayTagContainer> Closed;
	for (const UInventoryComponent* Inventory : Inventories)
	{
		const FGameplayTagContainer Own = Inventory->GetClosedRoles();
		Closed = Closed ? Closed->FilterExact(Own) : Own;
	}
	return Closed.Get(FGameplayTagContainer());
}

FGameplayTagContainer LootAreas::GetClosedRoles(const UWorld& World)
{
	TArray<const UInventoryComponent*> Inventories;
	for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (const UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr)
		{
			Inventories.Add(Inventory);
		}
	}
	if (!Inventories.IsEmpty())
	{
		return GetClosedRoles(Inventories);
	}
	const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
	return Layout ? Layout->GetClosedRoles(Layout->GetStartingAreas()) : FGameplayTagContainer();
}

int32 LootAreas::GetPlayerNumber(const APlayerController& Player)
{
	int32 Number = 0;
	for (FConstPlayerControllerIterator It = Player.GetWorld()->GetPlayerControllerIterator(); It && It->Get() != &Player; ++It)
	{
		++Number;
	}
	return Number;
}
