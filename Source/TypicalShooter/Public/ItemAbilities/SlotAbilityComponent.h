// Actions of the owner that exist without an item (ItemUpgrades R24: jump, dodge): each has a basic ability on its button, and the
// item in the slot of its role replaces it with its own, if it has one. Server only.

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
	bool bRequiresOpenArea = false;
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

	/** Server: Ability on InputId, unless the item in Role has its own. If true, neither ability is given until that area opens. */
	void AddBasicAbility(const FGameplayTag& Role, TSubclassOf<UGameplayAbility> Ability, int32 InputId, bool bRequiresOpenArea = false);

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
