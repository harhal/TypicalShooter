// The caster enemy (enemy tactics R19): mid range, no gun. With the attack token and the player in sight it stands and
// marks the floor under the player (a hazard zone, telegraphed for MarkDelay); the mark then burns for ZoneTime. The
// mark stays where it was put - the player steps out of it; it drives the player out of cover. A stop (stagger, combat
// left, death) during the mark removes it; casts are CastCooldown apart.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyCaster.generated.h"

class AEnemyHazardZone;
class UEnemyTelegraphComponent;
enum class EEnemyTelegraphKind : uint8;

UCLASS()
class TYPICALSHOOTER_API AEnemyCaster : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCaster();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0", Units = "cm"))
	float CastRange = 0.f;

	/** The mark only shows the spot this long, seconds: the time to step out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0"))
	float MarkDelay = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0", Units = "cm"))
	float ZoneRadius = 0.f;

	/** It burns this long, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0"))
	float ZoneTime = 0.f;

	/** Physical damage per second in the fire at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0"))
	float ZoneDamagePerSecond = 0.f;

	/** Seconds from the end of one mark to the next cast. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Caster", meta = (ClampMin = "0"))
	float CastCooldown = 0.f;

	/** The floor under the player is looked for this far down; without one the mark is at the player's feet. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Caster", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Caster")
	TSubclassOf<AEnemyHazardZone> ZoneClass;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** The zone of the latest cast while it exists. */
	AEnemyHazardZone* GetPendingZone() const { return Zone.Get(); }

	/** In CastRange and in sight from its eyes. */
	virtual bool CanAttack(const AActor* Target) const override;
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	virtual void StopAttack() override;
	/** It stands while it casts. */
	virtual bool IsAttackLocked() const override { return bCasting; }

protected:
	virtual void BeginPlay() override;

private:
	void StartCast(const AActor& Target);
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	FVector FindFloorUnder(const AActor& Target) const;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Caster")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	TWeakObjectPtr<AEnemyHazardZone> Zone;
	bool bCasting = false;
	double NextCastTime = 0.0;
};
