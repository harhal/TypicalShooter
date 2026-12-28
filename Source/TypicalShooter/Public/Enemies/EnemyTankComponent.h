// A fuel tank on an enemy's body (BossCentaur R13-R15): a body part with health of its own. Shots that hit it wound the enemy (with
// the weak spot attached to it) and use the tank up; an empty tank explodes once: the enemy loses a share of its full health past
// any armour, and everybody near is hurt. What is left takes no shots.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "EnemyTankComponent.generated.h"

struct FShotDamage;

DECLARE_MULTICAST_DELEGATE_OneParam(FEnemyTankDamagedNative, float /*Damage*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyTankExplodedDynamic, bool, bInstant);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyTankComponent : public UEnemyBodyPartComponent
{
	GENERATED_BODY()

public:
	/** The tank's own health, a share of the enemy's full health: it grows with the enemy's level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthShare = 0.f;

	/** What the enemy loses when it explodes, a share of its full health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank", meta = (ClampMin = "0", ClampMax = "1"))
	float OwnerLossShare = 0.f;

	/** The blast around it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank|Blast", meta = (ClampMin = "0", Units = "cm"))
	float BlastRadius = 0.f;

	/** Physical damage in the middle of the blast at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank|Blast", meta = (ClampMin = "0"))
	float BlastDamage = 0.f;

	/** Share of it at the edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank|Blast", meta = (ClampMin = "0", ClampMax = "1"))
	float BlastEdgeShare = 0.f;

	/** Every machine: it exploded. bInstant: before the enemy appeared here, show only what is left. */
	UPROPERTY(BlueprintAssignable, Category = "Tank")
	FEnemyTankExplodedDynamic OnExploded;

	/** Server: a shot took this much of the tank. */
	FEnemyTankDamagedNative& GetDamagedDelegate() { return DamagedDelegate; }

	UFUNCTION(BlueprintPure, Category = "Tank")
	bool HasExploded() const { return bExploded; }

	/** Server: what is left of its health. */
	float GetHealthLeft() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	/** It has health, and its explosion does something. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);
	void Explode();
	void ShowExploded(bool bInstant);

	UFUNCTION()
	void OnRep_Exploded();

	FEnemyTankDamagedNative DamagedDelegate;
	float DamageTaken = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Exploded)
	bool bExploded = false;
};
