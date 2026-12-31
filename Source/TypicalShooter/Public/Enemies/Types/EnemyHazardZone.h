// A hazard zone on the floor (the caster's mark, enemy tactics R19): a circle that first only marks the spot (ArmTime -
// the player sees it coming and steps out), then burns for BurnTime hurting everyone in it who is not an enemy, every
// DamageInterval. Server-driven and replicated: every client sees the circle, dim while marked, bright while burning.

#pragma once

#include "GameFramework/Actor.h"
#include "EnemyHazardZone.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyHazardZone : public AActor
{
	GENERATED_BODY()

public:
	AEnemyHazardZone();

	/** Who stands in it: this high above the floor counts. */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone", meta = (ClampMin = "0", Units = "cm"))
	float ReachHeight = 0.f;

	/** The circle: how thick it is, its colour, its glow while marked and while burning. */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone|Look", meta = (ClampMin = "0", Units = "cm"))
	float Thickness = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone|Look")
	FLinearColor Color = FLinearColor::Black;

	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone|Look", meta = (ClampMin = "0"))
	float MarkGlow = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone|Look", meta = (ClampMin = "0"))
	float BurnGlow = 0.f;

	/** The mark grows to its full size over its last second, from this share. */
	UPROPERTY(EditDefaultsOnly, Category = "Hazard Zone|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float MarkStartShare = 0.f;

	/** Seconds between damage ticks while it burns. */
	UPROPERTY(EditAnywhere, Category = "Hazard Zone", meta = (ClampMin = "0.05"))
	float DamageInterval = 0.f;

	/** Server: mark the spot for ArmTime, then burn DamagePerSecond (physical) for BurnTime and go away. */
	void Arm(float InRadius, float ArmTime, float BurnTime, float DamagePerSecond, AActor* InInstigator);

	UFUNCTION(BlueprintPure, Category = "Hazard Zone")
	bool IsBurning() const;

	UFUNCTION(BlueprintPure, Category = "Hazard Zone")
	float GetRadius() const { return Radius; }

	UStaticMeshComponent* GetCircle() const { return Circle; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	/** The caster's fire is for the player: enemies (its allies) walk through it unhurt. */
	virtual bool CanBurn(const AActor& Actor) const;
	/** Server: what a damage interval in the fire does to who stands in it. */
	virtual void BurnActor(AActor& Actor) const;
	AActor* GetDamageInstigator() const { return DamageInstigator.Get(); }

private:
	double GetServerTime() const;
	void Burn() const;
	void BuildCircle();
	void UpdateCircle() const;

	UPROPERTY(Replicated)
	float Radius = 0.f;

	/** Server world times: the mark turns to fire, the fire goes out. */
	UPROPERTY(Replicated)
	double BurnStart = 0.0;

	UPROPERTY(Replicated)
	double BurnEnd = 0.0;

	float Damage = 0.f;
	TWeakObjectPtr<AActor> DamageInstigator;
	double NextDamageTime = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Circle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CircleMaterial;
};
