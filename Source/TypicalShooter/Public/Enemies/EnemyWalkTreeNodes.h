// StateTree nodes of an enemy that walks on its own, without the group's roles and stand points (the leech): go up to the target,
// wander about, has it a target.

#pragma once

#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "EnemyWalkTreeNodes.generated.h"

class AAIController;

USTRUCT()
struct TYPICALSHOOTER_API FEnemyGoToTargetInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** Close enough, cm. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0))
	float AcceptanceRadius = 0.f;
};

/** Walks to the target wherever it goes, stops on exit; a target without a way to it is skipped (AEnemyCharacter::SkipTarget). */
USTRUCT(meta = (DisplayName = "Enemy: Go To Target", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyGoToTargetTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyGoToTargetInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyWanderInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** The next place is at most this far, cm. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0))
	float Radius = 0.f;

	/** Seconds it stands there. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0))
	float Pause = 0.f;

	/** Stands for so long already. */
	UPROPERTY()
	float Stood = 0.f;
};

/** Walks from one random place nearby to the next with a pause in between; stops on exit. */
USTRUCT(meta = (DisplayName = "Enemy: Wander", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyWanderTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyWanderInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyHasTargetConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** True while it has none instead. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;
};

USTRUCT(meta = (DisplayName = "Enemy: Has Target", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyHasTargetCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyHasTargetConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
