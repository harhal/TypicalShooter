// StateTree nodes that join the behaviour trees with the enemy's abilities (enemy behaviour trees R3, R4, R6, R8): use an
// ability and wait for its end, keep one in use, stand through a stagger; may an ability be used, has the enemy a tag.

#pragma once

#include "GameplayTagContainer.h"
#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "EnemyAbilityTreeNodes.generated.h"

class AAIController;

USTRUCT()
struct TYPICALSHOOTER_API FEnemyAbilityTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** Asset tag of the ability. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayTag Ability;
};

/** Uses the ability against the target; succeeds when it is done, fails when it is broken or did not start. Leaving the state breaks it. */
USTRUCT(meta = (DisplayName = "Enemy: Use Ability", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyUseAbilityTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyAbilityTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

/** Uses the ability whenever it can, next to whatever else the state does (no token asked). Leaving the state breaks it. */
USTRUCT(meta = (DisplayName = "Enemy: Keep Using Ability", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyKeepUsingAbilityTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyAbilityTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyStandStaggeredInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;
};

/** Stands still without the attack token until the stagger is over, then succeeds. */
USTRUCT(meta = (DisplayName = "Enemy: Stand Staggered", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyStandStaggeredTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyStandStaggeredInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyCanUseAbilityConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** Asset tag of the ability. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayTag Ability;

	/** An attack: only with the group's attack token and not from behind its cover. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bAsAttack = true;
};

/** The ability is ready, reaches the target and - as an attack - the enemy may attack now. */
USTRUCT(meta = (DisplayName = "Enemy: Can Use Ability", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyCanUseAbilityCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyCanUseAbilityConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyHasTagConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayTag Tag;

	/** True while it has not the tag instead. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;
};

/** The enemy's ability system has the tag now: a state, a cooldown, an effect. */
USTRUCT(meta = (DisplayName = "Enemy: Has Tag", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyHasTagCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyHasTagConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
