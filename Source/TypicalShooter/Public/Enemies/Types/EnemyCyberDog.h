// The melee enemy, "cyber dog" (enemy tactics R14): low and fast, it closes in (Pressure / Flank, band 0-150 cm). Its lunge is
// an ability (UEnemyLungeAbility) its behaviour tree uses; this class carries the attack's phase every client animates.
// Its weak spot is the head, low at the front. Its body is the DM-DH Robo Hound (Docs/Features/RoboHoundBody.md), animated by
// clips (CyberDogAnimation::Pick); it runs where it goes (no strafing). Killed, it falls as a ragdoll and goes dark.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/CyberDogAnimation.h"
#include "Enemies/Types/EnemyMeleeState.h"
#include "EnemyCyberDog.generated.h"

class UEnemyTelegraphComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyCyberDog : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCyberDog();

	/** Body clips (the skinned mesh is animated by UClipBlendAnimInstance). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog|Animation")
	FCyberDogClips Clips;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog|Animation")
	FCyberDogAnimTuning AnimTuning;

	UFUNCTION(BlueprintPure, Category = "Enemy|Cyber Dog")
	EEnemyMeleeState GetMeleeState() const { return MeleeState; }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** Summoned by the summoner it rises this long before it moves or attacks (the arrival clip's length); 0: ready at once. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Cyber Dog", meta = (ClampMin = "0", Units = "s"))
	float ArriveTime = 0.f;

	virtual void ArriveSummoned() override;
	virtual bool IsAttackLocked() const override;

	/** Server: the phase of the attack and how long it lasts at most. */
	void SetMeleeState(EEnemyMeleeState State, float Duration);

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	/** Every machine: it died, its lights go out. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Cyber Dog")
	void OnBodyDied();

private:
	/** Every machine but a dedicated server: the clip for the melee state and ground speed. */
	void UpdateAnimation() const;

	/** Server: when it has arrived. */
	double ArrivedAt = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Cyber Dog")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UFUNCTION()
	void OnRep_Dying();

	/** Server sets it on death; replicated, so the body goes dark on every machine. */
	UPROPERTY(ReplicatedUsing = OnRep_Dying)
	bool bDying = false;

	/** Replicated: clients animate the attack's phases. */
	UPROPERTY(Replicated)
	EEnemyMeleeState MeleeState = EEnemyMeleeState::Idle;

	/** Replicated: the phase's clip is played this fast. */
	UPROPERTY(Replicated)
	float MeleeStateDuration = 0.f;
};
