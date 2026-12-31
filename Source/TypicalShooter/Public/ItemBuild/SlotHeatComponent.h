// The heat of the inventory's slots (ItemUpgrades R17-R19, R21). It belongs to the slot, not to the item: another item in the
// slot finds it there. Every slot cools by the numbers of what works in it, a weapon in hand or not. Decided on the server, replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "ItemBuild/SlotHeat.h"
#include "SlotHeatComponent.generated.h"

class UItemBuildComponent;

DECLARE_MULTICAST_DELEGATE(FSlotHeatChangedDelegate);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSlotOverheatDelegate, int32 /*Slot*/, float /*LostHeat*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSlotJamDelegate, int32 /*Slot*/, bool /*bJammed*/);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USlotHeatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USlotHeatComponent();

	/** Follows InBuilds (null = none). Done automatically for the owner's item builds. */
	void SetBuilds(UItemBuildComponent* InBuilds);

	/** Server. False if nothing that heats works in Slot or it is jammed. */
	bool AddHeat(int32 Slot, float Amount);

	/** Server: Slot loses Rate per second on top of its item's cooling, instead of the slot cooled so before (R20). */
	void SetActiveCooling(int32 Slot, float Rate);
	void StopActiveCooling() { SetActiveCooling(INDEX_NONE, 0.f); }
	/** On the owner's machine: the cooling button of Slot was pressed. In the window it sees the heat drops at once, once a jam, and the
	 *  server is told; true if it did (R20a). */
	bool PressOverheat(int32 Slot);
	/** Server: the owner's machine hit the window. It is believed whatever the heat is here; only the jam and the once are checked. */
	bool AcceptOverheat(int32 Slot);
	/** The heat of a jammed Slot is in the window on this machine and it has not overheated yet. */
	bool CanOverheat(int32 Slot) const;
	/** Has overheated in the jam it is in. */
	bool HasOverheated(int32 Slot) const;
	/** Server. */
	FSlotOverheatDelegate& GetOverheatDelegate() { return OverheatDelegate; }
	/** Server: a slot has jammed, or it is cold again after that. */
	FSlotJamDelegate& GetJamDelegate() { return JamDelegate; }

	/** INDEX_NONE while none is. */
	int32 GetActivelyCooledSlot() const { return ActivelyCooledSlot; }
	/** Seconds till the heat of Slot is 0 if nothing changes; unset if it does not cool. */
	TOptional<float> GetTimeToCold(int32 Slot) const;

	/** Heat limit of what works in Slot; 0 = it does not heat. */
	float GetLimit(int32 Slot) const;
	/** Heat Slot loses per second now. */
	float GetCooling(int32 Slot) const;

	/** 0 for no such slot. */
	float GetHeat(int32 Slot) const;
	bool IsJammed(int32 Slot) const;
	/** Heat Slot can take until it jams; 0 while it is jammed or nothing that heats works in it. */
	float GetRoom(int32 Slot) const;

	/** A jump of the heat or another cooling rate (server; clients on replication). The even cooling tells nothing. */
	FSlotHeatChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	/** Server: every slot takes the cooling and the limit of what works in it now. */
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);
	/** Server: takes the cooling of what works in Slot and the active one. False if it was the same. */
	bool UpdateCooling(int32 Slot, double Now);
	/** Server world time (clients: the game state's estimate; worlds without a game state: local time). */
	double GetServerTime() const;

	/** The heat or a cooling rate jumped. */
	void NotifyChanged();
	/** Server: tells of the slots that have jammed or got cold since the last time, and wakes up when the next one gets cold. */
	void UpdateJams();

	/** The heat drops; returns how much. */
	float DropHeat(int32 Slot);

	UFUNCTION(Server, Reliable)
	void ServerOverheat(int32 Slot);

	UFUNCTION()
	void OnRep_Heats() { ChangedDelegate.Broadcast(); }

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
	FSlotHeatChangedDelegate ChangedDelegate;
	FSlotOverheatDelegate OverheatDelegate;
	FSlotJamDelegate JamDelegate;
	/** Server: the slots known to be jammed. */
	TSet<int32> JammedSlots;
	FTimerHandle ColdTimer;

	/** Parallel to the slots of the inventory's layout. */
	UPROPERTY(ReplicatedUsing = OnRep_Heats)
	TArray<FSlotHeat> Heats;

	UPROPERTY(ReplicatedUsing = OnRep_Heats)
	int32 ActivelyCooledSlot = INDEX_NONE;

	/** Server. */
	float ActiveCooling = 0.f;
};
