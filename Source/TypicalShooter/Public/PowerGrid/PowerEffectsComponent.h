// Applies the threshold effects of the owner's items (power grid R13, R13a; receiver abilities R8): on every power grid
// change, each reached step's character effect is active, and the stat bonuses of all reached steps are summed into the
// character stats (one UStatBonusEffect). Receivers and slots play no part. Server only; needs an ASC on the owner.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffectTypes.h"
#include "PowerEffectsComponent.generated.h"

class UAbilitySystemComponent;
class UInventoryItem;
class UPowerGridComponent;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPowerEffectsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPowerEffectsComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	/** A reached step of an item: the item and the index of the step in its fragment. */
	using FStepKey = TPair<TObjectKey<UInventoryItem>, int32>;
	/** Bonus per character stat. */
	using FBonusTable = TArray<float>;

	void Sync();
	void SyncCharacterEffects(UAbilitySystemComponent& InAsc, const UPowerGridComponent& Grid);
	void SyncStatBonuses(UAbilitySystemComponent& InAsc, const UPowerGridComponent& Grid);
	void ApplyStatBonuses(UAbilitySystemComponent& InAsc);
	void RemoveAll();
	void HandleGridChanged(UPowerGridComponent* Grid);

	static FBonusTable CollectStatBonuses(const UPowerGridComponent& Grid);

	TWeakObjectPtr<UPowerGridComponent> PowerGrid;
	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FDelegateHandle GridChangedHandle;

	TMap<FStepKey, FActiveGameplayEffectHandle> CharacterEffects;
	FActiveGameplayEffectHandle StatBonusHandle;
	FBonusTable AppliedBonuses;
};
