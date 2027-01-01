// The tie of the parasite, its tail with the sting (TieParasite R6), on every machine: it hangs, rises at whom it aims, darts out as far as
// the strike reaches and draws back. The server says which; the length at a moment is a function of time, so all see the same and the
// damage follows what is seen. X runs along the tie: the blueprint hangs the meshes of a tie RestLength long on it.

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

USTRUCT()
struct TYPICALSHOOTER_API FTieStrike
{
	GENERATED_BODY()

	UPROPERTY()
	ETieStingStep Step = ETieStingStep::Rest;

	/** Raised: at whom. */
	UPROPERTY()
	TObjectPtr<AActor> Target;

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

	/** The length of its meshes as the blueprint sets them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tie", meta = (ClampMin = "0", Units = "cm"))
	float RestLength = 0.f;

	/** How it hangs on a worker's neck; its own rotation is how a loose parasite holds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tie")
	FRotator HungRotation = FRotator::ZeroRotator;

	/** Every machine: the parasite sits on a neck. */
	void SetHung(bool bInHung) { bHung = bInHung; }

	/** Server. */
	void Raise(AActor& Target, float Duration);
	void DartOut(const FVector& Direction, float Length, float ExtendTime, float RetractTime);
	void Rest();

	ETieStingStep GetStep() const { return Strike.Step; }

	/** How far out the tip is now, cm. */
	UFUNCTION(BlueprintPure, Category = "Tie")
	float GetReach() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	double GetServerTime() const;
	void Show();

	UPROPERTY(Replicated)
	FTieStrike Strike;

	FRotator RestRotation = FRotator::ZeroRotator;
	bool bHung = false;
};
