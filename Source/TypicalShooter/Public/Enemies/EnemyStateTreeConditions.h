// StateTree conditions of the enemy behaviour (ST_Enemy_Positioning): which role the director gave the enemy. Used as enter
// conditions of the role states under Combat and on the transitions between them.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyRole.h"
#include "Enemies/Tactics/EnemyTacticalState.h"
#include "StateTreeConditionBase.h"
#include "EnemyStateTreeConditions.generated.h"

class AAIController;

USTRUCT()
struct TYPICALSHOOTER_API FEnemyHasRoleConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	EEnemyRole Role = EEnemyRole::Pressure;
};

/** The director coordinates this enemy and gave it Role. */
USTRUCT(meta = (DisplayName = "Enemy: Has Role", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyHasRoleCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyHasRoleConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

/** Where the enemy is relative to its cover (enemy tactics R12). */
UENUM(BlueprintType)
enum class EEnemyCoverPose : uint8
{
	/** Not settled in cover. */
	Open,
	/** Settled in cover: hidden or peeking. */
	InCover,
	Hidden,
	Peeking,
};

namespace EnemyCoverPose
{
	TYPICALSHOOTER_API bool Matches(EEnemyTacticalState State, EEnemyCoverPose Pose);
}

USTRUCT()
struct TYPICALSHOOTER_API FEnemyCoverPoseConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	EEnemyCoverPose Pose = EEnemyCoverPose::Open;
};

/** The enemy's tactical state is Pose (hidden / peeking in cover, or out of it). */
USTRUCT(meta = (DisplayName = "Enemy: Cover Pose", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyCoverPoseCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyCoverPoseConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct TYPICALSHOOTER_API FEnemyNotCoordinatedConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> Controller;
};

/** The director gives this enemy no role (it has no target). */
USTRUCT(meta = (DisplayName = "Enemy: Not Coordinated", Category = "Enemy"))
struct TYPICALSHOOTER_API FEnemyNotCoordinatedCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyNotCoordinatedConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
