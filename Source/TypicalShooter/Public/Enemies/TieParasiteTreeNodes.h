// StateTree nodes of the tie parasite (TieParasite R1, R5): does it sit on a worker, go up to whom it is after, have the worker walk.

#pragma once

#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "TieParasiteTreeNodes.generated.h"

class AAIController;

USTRUCT()
struct TYPICALSHOOTER_API FTieOnHostConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** True while it sits on nobody instead. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;
};

USTRUCT(meta = (DisplayName = "Tie: On Host", Category = "Enemy"))
struct TYPICALSHOOTER_API FTieOnHostCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTieOnHostConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FTieApproachInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	/** Close enough to who it is after, cm: a worker stands in a hole of the navmesh, so not less than that hole. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0))
	float Distance = 0.f;

	/** Who it is after moves: it looks for the way again this often, s. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = 0))
	float RepathTime = 0.f;

	UPROPERTY()
	float SinceRepath = 0.f;

	UPROPERTY()
	TObjectPtr<AActor> Approached;
};

/** Runs to the near side of its target, stops on exit; a worker without a way to them is skipped. */
USTRUCT(meta = (DisplayName = "Tie: Approach", Category = "Enemy"))
struct TYPICALSHOOTER_API FTieApproachTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTieApproachInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FTieRideInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;
};

/** The worker it sits on walks to its target once it is aggressive, stands on exit. */
USTRUCT(meta = (DisplayName = "Tie: Ride Host", Category = "Enemy"))
struct TYPICALSHOOTER_API FTieRideTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTieRideInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
