#include "InventoryAccess.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "PersonalContents.h"

bool InventoryAccess::IsAllowed(const APlayerController& Player, const UInventoryComponent* Inventory)
{
	const APawn* Pawn = Player.GetPawn();
	const AActor* InventoryOwner = Inventory ? Inventory->GetOwner() : nullptr;
	if (!Pawn || !InventoryOwner)
	{
		return false;
	}
	if (InventoryOwner == Pawn)
	{
		return true;
	}
	const APersonalContents* Contents = Cast<APersonalContents>(InventoryOwner);
	const AItemsContainer* Container = Contents ? Contents->GetContainer() : Cast<AItemsContainer>(InventoryOwner);
	return Container && Container->GetInventoryFor(&Player) == Inventory && Container->CanBeAccessedBy(Pawn);
}
