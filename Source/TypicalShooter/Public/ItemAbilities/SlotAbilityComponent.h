// Abilities of the slots (ItemUpgrades R24, R51): the item working in the slot of a role, a built-in one included, gives its own ability.
// Without one there may be a basic ability: the jump exists always. Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "SlotAbilityComponent.generated.h"

class UGameplayAbility;
class UInventoryItem;
class UItemBuildComponent;

USTRUCT()
struct FSlotAbility
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TSubclassOf<UGameplayAbility> Basic;

	FGameplayTag Role;
	int32 InputId = INDEX_NONE;
	FGameplayAbilitySpecHandle Granted;
	/** The item the granted ability is of; null = the basic one. */
	TWeakObjectPtr<UInventoryItem> Source;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USlotAbilityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USlotAbilityComponent();

	/** Server: Ability (null = none without an item) on InputId (INDEX_NONE = passive), unless the item in Role has its own. */
	void AddBasicAbility(const FGameplayTag& Role, TSubclassOf<UGameplayAbility> Ability, int32 InputId);

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);
	void Update(FSlotAbility& Slot) const;
	/** The item in the slot of Role that has its own ability. */
	UInventoryItem* FindItem(const FGameplayTag& Role) const;

	UPROPERTY(Transient)
	TArray<FSlotAbility> Slots;

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
};
