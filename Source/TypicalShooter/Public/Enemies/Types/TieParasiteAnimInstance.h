// What the body of the tie parasite tells its animation blueprint on every machine (TieParasite, "Модель и клипы"): what it is doing, whose
// neck it sits on and how its tie strikes. Which clip shows that is the blueprint's business.

#pragma once

#include "Animation/AnimInstance.h"
#include "TieParasiteAnimInstance.generated.h"

class AEnemyTieParasite;
class UAnimSequenceBase;

UENUM(BlueprintType)
enum class ETieParasiteBodyState : uint8
{
	Stand,
	Run,
	/** Crouches before it jumps on a neck. */
	Crouch,
	Fly,
	OnNeck,
	Stunned,
	Dead,
};

UCLASS(Abstract)
class TYPICALSHOOTER_API UTieParasiteAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	ETieParasiteBodyState GetBodyState() const { return BodyState; }
	float GetStrikeWeight() const { return StrikeWeight; }
	float GetStrikeStretch() const { return StrikeStretch; }
	const FRotator& GetStrikeTurn() const { return StrikeTurn; }
	bool IsSettled() const { return bSettled; }
	UAnimSequenceBase* GetGrip() const { return Grip; }

	/** How it holds the neck of a body of the office workers' kit, by the body's name. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie")
	TMap<FName, TObjectPtr<UAnimSequenceBase>> Grips;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	ETieParasiteBodyState BodyState = ETieParasiteBodyState::Stand;

	/** It got into the state long ago: on a neck it holds on, stunned it lies. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	bool bSettled = true;

	/** Of Grips, for the worker it sits on. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	TObjectPtr<UAnimSequenceBase> Grip;

	/** 0 = the tie is the body's, 1 = it strikes. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	float StrikeWeight = 0.f;

	/** 0 = the tie at its own length, 1 = at Strike Length. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	float StrikeStretch = 0.f;

	/** From straight ahead to where the tie points, in the space of the mesh. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	FRotator StrikeTurn = FRotator::ZeroRotator;

	/** How long the clip of sitting down goes on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float SeatTime = 0.f;

	/** How long the clip of falling on the back goes on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float FallTime = 0.f;

	/** It runs from this speed on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float RunSpeed = 0.f;

	/** The length of the tie in the long pose of the strike. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "cm"))
	float StrikeLength = 0.f;

	/** The tie gets from the body's pose to the strike and back in so long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float StrikeBlendTime = 0.f;

private:
	ETieParasiteBodyState FindState(const AEnemyTieParasite& Parasite) const;
	void SetState(ETieParasiteBodyState State, float DeltaSeconds);
	void FollowSting(const AEnemyTieParasite& Parasite, float DeltaSeconds);

	float StateTime = 0.f;
	/** What it was in when first seen, it has been in for long. */
	bool bSeen = false;
	bool bFoundSo = true;
};
