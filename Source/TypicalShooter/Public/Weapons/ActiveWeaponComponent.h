// Which of the weapon slots is in hand (ItemUpgrades R16): picked by its place in the inventory's row, or the next one that has a
// weapon. Decided on the server, replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ActiveWeaponComponent.generated.h"

class UItemBuildComponent;

DECLARE_MULTICAST_DELEGATE(FActiveWeaponChangedDelegate);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UActiveWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UActiveWeaponComponent();

	/** Follows InBuilds (null = none). Done automatically for the owner's item builds. */
	void SetBuilds(UItemBuildComponent* InBuilds);

	/** Index of a slot of the inventory's layout; INDEX_NONE while no slot has a weapon. */
	int32 GetActiveSlot() const { return ActiveSlot; }

	/** The weapon slots as they lie in the inventory, left to right. */
	TArray<int32> GetWeaponSlots() const;

	/** Takes the weapon at Position of GetWeaponSlots; a client asks the server. False if no weapon works there. */
	bool SelectAt(int32 Position);
	/** Takes the next weapon to the right (Direction > 0) or to the left, round the row; slots without one are skipped.
	 *  A client asks the server. False if there is no other weapon. */
	bool Step(int32 Direction);

	/** Another slot is in hand (server; clients on replication). */
	FActiveWeaponChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	bool HasWeapon(int32 Slot) const;
	bool Select(int32 Slot);
	void SetActiveSlot(int32 Slot);
	/** Server: a weapon taken out of the hand gives way to the first slot that has one. */
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);

	UFUNCTION(Server, Reliable)
	void ServerSelect(int32 Slot);

	UFUNCTION()
	void OnRep_ActiveSlot() { ChangedDelegate.Broadcast(); }

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
	FActiveWeaponChangedDelegate ChangedDelegate;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveSlot)
	int32 ActiveSlot = INDEX_NONE;
};
