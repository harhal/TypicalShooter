// What the body of the tie parasite tells its animation blueprint on every machine (TieParasite, "Модель и клипы"): what it is doing, whose
// neck it sits on, what its tie does and at whom it is turned. Which clip shows that is the blueprint's business.

#pragma once

#include "Animation/AnimInstance.h"
#include "Enemies/Types/TieStingComponent.h"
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
	float GetTieWeight() const { return TieWeight; }
	ETieMove GetTieMove() const { return TieMove; }
	bool IsFromLeft() const { return bFromLeft; }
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

	/** 0 = the tie hangs or stands as the clip of the body has it, 1 = it is alive: watches or strikes. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	float TieWeight = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	ETieMove TieMove = ETieMove::Search;

	/** How far it got with a move of the strike: the time in the clip, which lasts a second. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	float MoveTime = 0.f;

	/** Drawn back past the left side of the head. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	bool bFromLeft = false;

	/** Strikes from a neck, not from its own back. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	bool bFromNeck = false;

	/** How far the strike goes, cm: a shorter one is a lower arc. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	float StrikeLength = 0.f;

	/** Where the tie is turned to, in the space of the mesh. */
	UPROPERTY(BlueprintReadOnly, Category = "Tie")
	FRotator TieTurn = FRotator::ZeroRotator;

	/** The curve of the clips by which the light of the body grows: 1 = twice as bright. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie")
	FName GlowCurve;

	/** The parameter of the body's material that the curve raises. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie")
	FName GlowParameter;

	/** How long the clip of sitting down goes on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float SeatTime = 0.f;

	/** How long the clip of falling on the back goes on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float FallTime = 0.f;

	/** It runs from this speed on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float RunSpeed = 0.f;

	/** The tie comes to life and hangs down again in so long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "s"))
	float TieBlendTime = 0.f;

private:
	ETieParasiteBodyState FindState(const AEnemyTieParasite& Parasite) const;
	void SetState(ETieParasiteBodyState State, float DeltaSeconds);
	void FollowSting(const AEnemyTieParasite& Parasite, float DeltaSeconds);

	void Glow();

	/** Of the material, before the curve. */
	float RestGlow = -1.f;
	float ShownGlow = 0.f;

	float StateTime = 0.f;
	/** What it was in when first seen, it has been in for long. */
	bool bSeen = false;
	bool bFoundSo = true;
};
