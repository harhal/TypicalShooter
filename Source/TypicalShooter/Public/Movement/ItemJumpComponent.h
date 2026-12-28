// The jump of the item in the jump slot (ItemUpgrades R24): instead of the character's own jump its owner has the item's number of
// jumps, speed and, if the item has one, ability; what the item lacks stays the character's own. The number of jumps is set on every
// machine, as the movement predicts it; the speed and the ability come from the server.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "Templates/SubclassOf.h"
#include "ItemJumpComponent.generated.h"

class ACharacter;
class UGameplayAbility;
class UInventoryItem;
class UItemBuildComponent;
struct FItemBuildValues;

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UItemJumpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UItemJumpComponent();

	/** Server: the owner's own jump, given at once and bound to InputId, as the item's one will be. */
	void SetBasicAbility(TSubclassOf<UGameplayAbility> Ability, int32 InputId);

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { Update(); }
	void Update();
	/** Server. */
	void UpdateSpeed(const ACharacter& Character, const FItemBuildValues* Values) const;
	/** Server: gives the ability of Item, or the basic one, in place of the last given. */
	void UpdateAbility(UInventoryItem* Item);

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;

	UPROPERTY(Transient)
	TSubclassOf<UGameplayAbility> BasicAbility;

	int32 AbilityInput = INDEX_NONE;
	FGameplayAbilitySpecHandle Granted;
	/** Source of the granted ability; null = the basic one. */
	TWeakObjectPtr<UInventoryItem> GrantedBy;
};
