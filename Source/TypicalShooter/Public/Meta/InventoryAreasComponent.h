// The opened inventory areas between the player's save and the run (ItemUpgrades R27, R28): the save lives on the player's own
// machine, the inventory on the server. A pawn that got its player asks the server to open the saved areas; an area opened
// later is opened by the server first and then saved on the player's machine.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryAreasComponent.generated.h"

class AController;
class APawn;
class UInventoryComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UInventoryAreasComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryAreasComponent();

	/** The player's machine tells the server which areas are saved on it; elsewhere nothing happens. Done by itself when the pawn gets
	 *  its player; the pawn calls it once more after its inventory got the slots. */
	void OpenSaved();

	/** The player's machine: opens Area of the pawn's inventory now and for good. Nothing happens if the server refuses (no such
	 *  area, open already). */
	void RequestOpen(int32 Area);

	/** The player's machine: forgets every opened area, only the starting ones stay open. Items lying in the closed ones stay
	 *  there and take no part in the item builds until the area opens again. */
	void RequestCloseAll();

	static UInventoryAreasComponent* Find(const AActor* Pawn);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	UFUNCTION(Server, Reliable)
	void ServerOpenSaved(const TArray<int32>& Areas);
	UFUNCTION(Server, Reliable)
	void ServerOpen(int32 Area);
	UFUNCTION(Server, Reliable)
	void ServerCloseAll();
	UFUNCTION(Client, Reliable)
	void ClientSaveArea(int32 Area);

	UInventoryComponent* GetInventory() const;
};
