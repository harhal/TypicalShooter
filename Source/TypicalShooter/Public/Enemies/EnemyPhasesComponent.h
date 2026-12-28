// Phases of a boss (BossCentaur R18-R21): as its health falls it goes from phase to phase, never back, and each phase changes its
// numbers: pauses, cooldowns, stun, what the body and the tanks take. Who has a number to change asks for the current phase;
// an attack already begun goes on with what it started with.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "EnemyPhasesComponent.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyCooldownScale
{
	GENERATED_BODY()

	/** The ability with this asset tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (Categories = "Enemy.Ability"))
	FGameplayTag Ability;

	/** Times its cooldown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	float Scale = 1.f;
};

/** What a phase changes against the first one; as created it changes nothing. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyPhase
{
	GENERATED_BODY()

	/** It begins when this share of the full health is left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthShare = 0.f;

	/** Abilities not named here keep their cooldown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	TArray<FEnemyCooldownScale> CooldownScales;

	/** Times the pauses after its attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	float PauseScale = 1.f;

	/** The zone of its rocket storm is this many rings wider: more rockets, a longer way out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	int32 ExtraRocketRings = 0;

	/** Times how long a stun lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	float StunScale = 1.f;

	/** Times the damage of hits on the body, not on the tanks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	float BodyDamageScale = 1.f;

	/** Times what is left of the tanks' health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	float TankHealthScale = 1.f;
};

namespace EnemyPhases
{
	/** The phase at HealthShare of the full health, 0 = the first; Later: the phases after it, in order. Never before Current. */
	TYPICALSHOOTER_API int32 Choose(TConstArrayView<FEnemyPhase> Later, float HealthShare, int32 Current);
}

DECLARE_MULTICAST_DELEGATE_TwoParams(FEnemyPhaseChangedNative, int32 /*Phase*/, bool /*bInstant*/);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyPhasesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyPhasesComponent();

	/** The phases after the first, each beginning at less health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phases")
	TArray<FEnemyPhase> Later;

	/** 0 = the first. */
	UFUNCTION(BlueprintPure, Category = "Phases")
	int32 GetPhase() const { return Phase; }

	/** Every machine. bInstant: it was in that phase before it appeared here. */
	FEnemyPhaseChangedNative& GetChangedDelegate() { return ChangedDelegate; }

	/** What Enemy's phase changes now: nothing in the first one and for an enemy without phases. */
	static const FEnemyPhase& Of(const AActor* Enemy);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	/** The phases go down in health, their scales leave something. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	void HandleHealthChanged();
	float ScaleDamage(const FHitResult& Hit) const;

	UFUNCTION()
	void OnRep_Phase();

	FEnemyPhaseChangedNative ChangedDelegate;

	UPROPERTY(ReplicatedUsing = OnRep_Phase)
	int32 Phase = 0;
};
