// The heat of the inventory's slots (ItemUpgrades R17-R19, R21). It belongs to the slot, not to the item: another weapon in the
// slot finds it there. Every slot cools by the numbers of the weapon in it, in hand or not. Decided on the server, replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/WeaponHeat.h"
#include "WeaponHeatComponent.generated.h"

class UItemBuildComponent;

DECLARE_MULTICAST_DELEGATE(FWeaponHeatChangedDelegate);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UWeaponHeatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponHeatComponent();

	/** Follows InBuilds (null = none). Done automatically for the owner's item builds. */
	void SetBuilds(UItemBuildComponent* InBuilds);

	/** Server. False if nothing that heats works in Slot or it is jammed. */
	bool AddHeat(int32 Slot, float Amount);

	/** Server: Slot loses Rate per second on top of its weapon's cooling, instead of the slot cooled so before (R20). */
	void SetActiveCooling(int32 Slot, float Rate);
	void StopActiveCooling() { SetActiveCooling(INDEX_NONE, 0.f); }
	/** INDEX_NONE while none is. */
	int32 GetActivelyCooledSlot() const { return ActivelyCooledSlot; }
	/** Seconds till the heat of Slot is 0 if nothing changes; unset if it does not cool. */
	TOptional<float> GetTimeToCold(int32 Slot) const;

	/** 0 for no such slot. */
	float GetHeat(int32 Slot) const;
	bool IsJammed(int32 Slot) const;

	/** A jump of the heat or another cooling rate (server; clients on replication). The even cooling tells nothing. */
	FWeaponHeatChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	/** Server: every slot takes the cooling and the limit of what works in it now. */
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);
	/** Server: takes the cooling of what works in Slot and the active one. False if it was the same. */
	bool UpdateCooling(int32 Slot, double Now);
	/** Heat limit of what works in Slot; 0 = it does not heat. */
	float GetLimit(int32 Slot) const;
	/** Server world time (clients: the game state's estimate; worlds without a game state: local time). */
	double GetServerTime() const;

	UFUNCTION()
	void OnRep_Heats() { ChangedDelegate.Broadcast(); }

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
	FWeaponHeatChangedDelegate ChangedDelegate;

	/** Parallel to the slots of the inventory's layout. */
	UPROPERTY(ReplicatedUsing = OnRep_Heats)
	TArray<FWeaponHeat> Heats;

	UPROPERTY(ReplicatedUsing = OnRep_Heats)
	int32 ActivelyCooledSlot = INDEX_NONE;

	/** Server. */
	float ActiveCooling = 0.f;
};
