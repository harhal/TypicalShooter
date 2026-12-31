// What one player finds in a container with a loot table (LootGeneration R16): an inventory of its own, replicated only to
// that player. The server spawns it when they open the container for the first time (AItemsContainer::OpenFor).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PersonalContents.generated.h"

class AItemsContainer;
class UInventoryComponent;

UCLASS(NotPlaceable, NotBlueprintable)
class TYPICALSHOOTER_API APersonalContents : public AActor
{
	GENERATED_BODY()

public:
	APersonalContents();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: empty contents of InContainer for Player, as big as the container. */
	static APersonalContents* Spawn(AItemsContainer& InContainer, APlayerController& Player);

	AItemsContainer* GetContainer() const { return Container; }
	UInventoryComponent* GetInventory() const { return Inventory; }

private:
	/** The player's machine: the container learns about it, the opened screen shows it. */
	UFUNCTION()
	void OnRep_Container();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(ReplicatedUsing = OnRep_Container)
	TObjectPtr<AItemsContainer> Container;
};
