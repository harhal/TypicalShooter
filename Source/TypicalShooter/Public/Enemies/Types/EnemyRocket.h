// A rocket of the centaur's storm (BossCentaur R8, R25): from the salvo on a circle shows where it lands; the rocket goes straight up
// from the launcher out of sight, falls on the circle from above and explodes. The spot does not move. The server explodes it;
// every machine sees the same flight, counted by the server's time. Its enemy dead, it is gone with the circle.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Push/HitPush.h"
#include "EnemyRocket.generated.h"

class AEnemyCharacter;
class UStaticMeshComponent;

/** The way of a rocket: up from From to RiseTop, out of sight, down from FallTop on Spot. */
struct TYPICALSHOOTER_API FEnemyRocketFlight
{
	FVector From = FVector::ZeroVector;
	FVector Spot = FVector::ZeroVector;
	/** Heights in the world. */
	double RiseTop = 0.0;
	double FallTop = 0.0;
	float RiseTime = 0.f;
	float FallTime = 0.f;

	/** Where it is; unset while it is not seen: still in the launcher or over the top. */
	TOptional<FVector> Find(float SinceRise, float UntilLanding) const;
};

UCLASS()
class TYPICALSHOOTER_API AEnemyRocket : public AActor
{
	GENERATED_BODY()

public:
	AEnemyRocket();

	/** From the launcher up out of sight, and from the top down on the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "s"))
	float RiseTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "s"))
	float FallTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float BlastRadius = 0.f;

	/** Physical damage in the middle at level 1 (the enemy level scales it like shots), and its share at the edge. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0"))
	float BlastDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", ClampMax = "1"))
	float BlastEdgeShare = 0.f;

	/** In the middle too, with the same share at the edge. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket")
	FHitPush BlastPush;

	/** It explodes this high over the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float BlastHeight = 0.f;

	/** How high over the launcher and over the circle it is seen, less under a ceiling: it keeps CeilingGap from it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rocket", meta = (ClampMin = "0", Units = "cm"))
	float TopHeight = 0.f;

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

	/** Server: Source fires it from From at Spot on the floor; it goes up after RiseDelay and lands after LandingDelay. */
	static AEnemyRocket* Launch(TSubclassOf<AEnemyRocket> Class, AEnemyCharacter& Source, const FVector& From, const FVector& Spot,
		float RiseDelay, float LandingDelay);

	/** Every machine: it exploded (sound, effects). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Rocket")
	void OnExploded();

	/** Until it lands. */
	UFUNCTION(BlueprintPure, Category = "Rocket")
	float GetTimeLeft() const;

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
	/** The height over Point up to which it is seen: it fits under the ceiling. */
	double FindTop(const FVector& Point) const;
	UStaticMeshComponent* MakePiece(bool bCircle);
	void PlaceBody() const;

	UPROPERTY(Replicated)
	FVector_NetQuantize From = FVector::ZeroVector;

	/** Server world time it leaves the launcher and lands. */
	UPROPERTY(Replicated)
	double RiseTimestamp = 0.0;

	UPROPERTY(Replicated)
	double LandTime = 0.0;

	TWeakObjectPtr<AEnemyCharacter> Source;
	FEnemyRocketFlight Flight;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Circle;
};
