// Dodge (ItemUpgrades R24, R51): the ability of the item in the dodge slot, the built-in one included: a short dash along the ground plane where
// the character is going, straight ahead if it stands. The item says how far; each dash heats the slot, and a jammed slot has to cool down.
// It stops at an enemy, or goes through all of them if the item has the trait Item.Trait.PassesEnemies (R53).
// Local predicted: the owning client dashes at once and tells the server the direction. Triggers come from the server.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "ItemAbilities/DodgeEnemies.h"
#include "ItemAbilities/ItemAbility.h"
#include "DodgeGameplayAbility.generated.h"

class ACharacter;
class UPrimitiveComponent;
struct FHitResult;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API UDodgeGameplayAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	UDodgeGameplayAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	/** Of every dodge: a longer one takes more time. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0", ForceUnits = "cm/s"))
	float Speed = 0.f;

private:
	/** The item dashes somewhere and its slot is not jammed. */
	bool IsReady() const;
	/** Where the controlling machine wants to go. */
	static FVector FindDirection(const ACharacter& Character);
	/** The owning client tells the server the direction; the server waits for it. */
	void SendDirection(const FVector& Direction) const;
	void WaitForDirection();
	void HandleDirection(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag);

	void Dash(const FVector& Direction);
	UFUNCTION()
	void HandleFinished();
	/** The dash ran into something: an enemy stops it. */
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* OwnComponent, AActor* Other, UPrimitiveComponent* OtherComponent, FVector Impulse, const FHitResult& Hit);
	/** Server, of a dash through enemies. */
	UFUNCTION()
	void HandleMoved(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);
	void TriggerEnemy(const FGameplayTag& Kind, AActor& Enemy, const FVector& Location, const FVector& Normal);
	/** Of the dash itself. */
	void TellDash(const FGameplayTag& Kind);
	/** Listens to the movement of the dash or stops listening. */
	void Watch(ACharacter& Character, bool bPassesEnemies);
	void StopWatching(ACharacter& Character);

	FDelegateHandle DirectionHandle;
	FVector DashDirection = FVector::ZeroVector;
	bool bDashing = false;
	FDodgeEnemies Passing;
};
