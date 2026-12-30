// The upgrades of the slots' base power between the player's save and the run (ItemUpgrades R46): the save lives on the player's
// own machine, the slots on the server. A pawn that got its player tells the server the saved levels; an upgrade is made by the
// server first and then saved on the player's machine.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SlotLevelsComponent.generated.h"

class AController;
class APawn;
class UItemBuildComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USlotLevelsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USlotLevelsComponent();

	/** The player's machine: Slot goes one level up, now and for good. Nothing happens if the server refuses (no such slot, the
	 *  last level). */
	void RequestUpgrade(int32 Slot);

	/** The player's machine: every slot is as at the start again, in the save too. */
	void RequestReset();

	static USlotLevelsComponent* Find(const AActor* Pawn);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController) { SendSaved(); }
	/** The player's machine tells the server its saved levels; elsewhere nothing happens. */
	void SendSaved();

	UFUNCTION(Server, Reliable)
	void ServerSetLevels(const TArray<int32>& Levels);
	UFUNCTION(Server, Reliable)
	void ServerUpgrade(int32 Slot);
	UFUNCTION(Client, Reliable)
	void ClientSaveLevel(int32 Slot, int32 Level);

	UItemBuildComponent* GetBuilds() const;
};
