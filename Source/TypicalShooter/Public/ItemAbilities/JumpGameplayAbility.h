// Jump as a GAS ability (power grid R6c; ItemUpgrades R24, R51): the character's own one, or the one of the item in the jump slot. The item
// says how many jumps there are till the landing and how fast they are; what it lacks stays the character's own.
// Activates only when the character can jump: on the ground, and in the air while there are jumps left.
// The item is told of the jumps and landings the server has made (R52).
// Local predicted: the owning client jumps at once, CharacterMovement replicates the move.

#pragma once

#include "CoreMinimal.h"
#include "ItemAbilities/ItemAbility.h"
#include "JumpGameplayAbility.generated.h"

class ACharacter;
struct FHitResult;

UCLASS()
class TYPICALSHOOTER_API UJumpGameplayAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	UJumpGameplayAbility();

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** Releasing the button stops the jump (variable jump height if the movement allows holding). */
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual void OnBuildChanged_Implementation() override;
	virtual void OnRemovedFromSlot_Implementation() override;

private:
	/** The number of the item, or Own if it has none. */
	float GetNumber(const FGameplayTag& Property, float Own) const;
	/** The server and the machine that predicts the jump. */
	void TakeCount(ACharacter& Character) const;
	/** Server: the count and the speed, which is replicated. */
	void TakeNumbers() const;
	static void SetSpeed(const ACharacter& Character, float Speed);

	/** Server, for an item. The ability itself may start before or after the move it asks for. */
	UFUNCTION()
	void HandleMoved(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);
	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	/** ACharacter::JumpCurrentCount of the last move. */
	int32 JumpsMade = 0;
};
