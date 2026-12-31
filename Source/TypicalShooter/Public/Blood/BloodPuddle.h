// Blood on the floor, at most one portion (BloodAndLeech R1, R3): its size tells how much. The server decides how much there is,
// every machine shows it. The blueprint gives the body at the size of a full puddle.

#pragma once

#include "GameFramework/Actor.h"
#include "BloodPuddle.generated.h"

class UStaticMeshComponent;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API ABloodPuddle : public AActor
{
	GENERATED_BODY()

public:
	ABloodPuddle();

	/** 0-1, 1 is full. */
	UFUNCTION(BlueprintPure, Category = "Blood")
	float GetPortions() const { return Portions; }

	/** Server. */
	void SetPortions(float InPortions);

	/** Server: takes up to Wanted portions out, returns how much there was. The empty puddle is gone. */
	float Drink(float Wanted);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	UFUNCTION()
	void OnRep_Portions();

	UPROPERTY(ReplicatedUsing = OnRep_Portions)
	float Portions = 0.f;

	/** As large as Portions of a full puddle. */
	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<USceneComponent> Spread;

	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> Body;
};
