// What the body of an enemy with one telegraphed ability (the summoner's ritual, the caster's mark) tells its animation blueprint
// on every machine: the state it is in and the hits it takes (Docs/Features/SummonerBody.md R8, R10, R11,
// Docs/Features/CasterBody.md R10-R12). Which clip a state plays and how a hit rocks the pose is the blueprint's business.

#pragma once

#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "EnemyBodyStateComponent.generated.h"

struct FGameplayTag;

UENUM(BlueprintType)
enum class EEnemyBodyState : uint8
{
	Calm,
	/** Uses its ability. */
	Ability,
	/** The ability came to its end; stays until the next use or a stagger. */
	AbilityDone,
	/** The ability was broken; stays until the next use or a stagger. */
	AbilityBroken,
	Stagger,
	Death,
};

/** bInstant: the body just appeared here in this state, show it so without playing how it got there. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnemyBodyStateChanged, EEnemyBodyState, NewState, bool, bInstant);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyBodyStateComponent : public UEnemyBodyHitsComponent
{
	GENERATED_BODY()

public:
	/** Every machine. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FEnemyBodyStateChanged OnStateChanged;

	/** Server, every frame, by the enemy that owns it: the state follows its use of Ability, its stagger and its death. */
	void Follow(const FGameplayTag& Ability);

	UFUNCTION(BlueprintPure, Category = "Body")
	EEnemyBodyState GetState() const { return State; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void SetState(EEnemyBodyState NewState);

	UFUNCTION()
	void OnRep_State();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	EEnemyBodyState State = EEnemyBodyState::Calm;

	/** Server: the ability was in use a frame ago. */
	bool bWasUsing = false;
	/** Server: how the last use ended; a stagger forgets it. */
	EEnemyBodyState Outcome = EEnemyBodyState::Calm;
};
