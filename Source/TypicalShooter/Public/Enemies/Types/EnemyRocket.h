// A rocket on its way to a spot on the floor (the centaur's rocket storm, BossCentaur R8, R25): a circle shows where it lands from
// the moment it is launched, the rocket flies there in an arc and explodes. The spot does not move. The server explodes it;
// every machine sees the same flight, counted from the time it lands. Its enemy dead, it is gone with the circle.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyRocket.generated.h"

class AEnemyCharacter;
class UStaticMeshComponent;

namespace EnemyRocketFlight
{
	/** Where it is after Share of the flight; at the top of the arc it is Arc over the straight line. */
	TYPICALSHOOTER_API FVector GetLocation(const FVector& From, const FVector& To, float Arc, float Share);
}

UCLASS()
class TYPICALSHOOTER_API AEnemyRocket : public AActor
{
	GENERATED_BODY()

public:
	AEnemyRocket();

	/** From the launch to the explosion: the time to leave the circle. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "s"))
	float FlightTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float BlastRadius = 0.f;

	/** Physical damage in the middle at level 1 (the enemy level scales it like shots), and its share at the edge. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0"))
	float BlastDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", ClampMax = "1"))
	float BlastEdgeShare = 0.f;

	/** It explodes this high over the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float BlastHeight = 0.f;

	/** How high its arc goes, less under a low ceiling: it keeps CeilingGap from it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float ArcHeight = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float CeilingGap = 0.f;

	/** Grey box: the rocket's size (X along its flight), the circle's thickness, the colour and the glow of both. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket|Look")
	FVector BodySize = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket|Look", meta = (ClampMin = "0", Units = "cm"))
	float CircleThickness = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket|Look")
	FLinearColor Color = FLinearColor::Black;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket|Look", meta = (ClampMin = "0"))
	float Glow = 0.f;

	/** Server: Source launches it from From at Spot on the floor. */
	static AEnemyRocket* Launch(TSubclassOf<AEnemyRocket> Class, AEnemyCharacter& Source, const FVector& From, const FVector& Spot);

	/** Every machine: it exploded (sound, effects). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rocket")
	void OnExploded();

	/** 0 at the launch, 1 when it lands. */
	UFUNCTION(BlueprintPure, Category = "Rocket")
	float GetFlightShare() const;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

private:
	double GetServerTime() const;
	void Explode();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastExploded();

	void HandleSourceDied(AEnemyCharacter* Dead);
	/** The arc that fits under the ceiling. */
	float FindArc() const;
	UStaticMeshComponent* MakePiece(bool bCircle);
	void PlaceBody() const;

	UPROPERTY(Replicated)
	FVector_NetQuantize From = FVector::ZeroVector;

	/** Server world time it lands. */
	UPROPERTY(Replicated)
	double LandTime = 0.0;

	TWeakObjectPtr<AEnemyCharacter> Source;
	float Arc = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Circle;
};
