// The tie of the parasite, its tail with the sting (TieParasite R5b, R6), on every machine: it watches somebody, is drawn back to strike,
// darts out as far as the strike reaches and draws back. The server says which; how far it got is a function of time, so all see the same
// and the damage follows what is seen. X points at whom it is turned to; the animation blueprint bends the tie along it.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Engine/NetSerialization.h"
#include "TieStingComponent.generated.h"

UENUM()
enum class ETieStingStep : uint8
{
	Rest,
	/** Aims, the warning. */
	Raised,
	/** Darts out and draws back. */
	Out,
};

/** What the tie does now, for the pose. */
UENUM(BlueprintType)
enum class ETieMove : uint8
{
	/** Looks at somebody. */
	Watch,
	/** Nobody in sight. */
	Search,
	WindUp,
	DartOut,
	DrawBack,
};

USTRUCT()
struct TYPICALSHOOTER_API FTieStrike
{
	GENERATED_BODY()

	UPROPERTY()
	ETieStingStep Step = ETieStingStep::Rest;

	/** Raised: at whom. */
	UPROPERTY()
	TObjectPtr<AActor> Target;

	/** Raised: follows the target for so long, then holds its aim. */
	UPROPERTY()
	float AimTime = 0.f;

	/** It is drawn back past the left side of the head. */
	UPROPERTY()
	bool bFromLeft = false;

	/** Out: which way. */
	UPROPERTY()
	FVector_NetQuantizeNormal Direction = FVector::ForwardVector;

	/** Server world time the step began. */
	UPROPERTY()
	double StartTime = 0.0;

	/** Raised: how long it rises. Out: how long it takes to its full length. */
	UPROPERTY()
	float Duration = 0.f;

	UPROPERTY()
	float RetractTime = 0.f;

	/** How far it reaches, cm. */
	UPROPERTY()
	float Length = 0.f;

	/** How far out the tip is at Now, cm. */
	float GetReach(double Now) const;
};

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UTieStingComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UTieStingComponent();

	/** It turns after whom it watches this fast: a little late, as a snake does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0"))
	float FollowSpeed = 0.f;

	/** A target this close to straight ahead is passed on either side of the head. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "deg"))
	float StraightAngle = 0.f;

	/** Server: whom it looks at; null = nobody is in sight. */
	void Watch(AActor* Somebody) { Watched = Somebody; }

	/** Server: drawn back for Duration, follows Target for AimTime of it. Past the side of the head away from Target. */
	void Raise(AActor& Target, float Duration, float AimTime);
	void DartOut(const FVector& Direction, float Length, float ExtendTime, float RetractTime);
	void Rest();

	ETieStingStep GetStep() const { return Strike.Step; }

	/** What it does now and how far it got with that, 0..1; only the strike has an end. */
	ETieMove GetMove(float& OutProgress) const;
	bool IsFromLeft() const { return Strike.bFromLeft; }

	/** How far the strike goes that it is at, cm. */
	float GetStrikeLength() const { return Strike.Length; }

	/** How far out the tip is now, cm. */
	UFUNCTION(BlueprintPure, Category = "Tie")
	float GetReach() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	double GetServerTime() const;
	bool IsFromLeftOf(const AActor& Target) const;

	/** Whom it turns to now; null = straight ahead. */
	const AActor* GetLookedAt() const;

	UPROPERTY(Replicated)
	FTieStrike Strike;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Watched;

	FQuat Aim = FQuat::Identity;
};
