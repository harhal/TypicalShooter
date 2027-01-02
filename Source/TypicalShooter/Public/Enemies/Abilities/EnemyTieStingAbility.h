// The strike of the tie parasite's sting (TieParasite R1, R6): the tie rises and aims, stops aiming a moment before it darts out straight, hits the
// first thing on its way and draws back, and the pause after it is the time to answer. From a worker's neck it reaches metres, loose it is
// short: two blueprints with their own numbers. How far it strikes is one number, Range: the blow ends where it was aimed, at most that far.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyTieStingAbility.generated.h"

class AEnemyTieParasite;
class UEnemyAbilitiesComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyTieStingAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** The strike from a worker's neck; else the one of a loose parasite. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting")
	bool bFromHost = false;

	/** The tie rises: the warning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0", Units = "s"))
	float RaiseTime = 0.f;

	/** The end of RaiseTime in which it no longer follows the target: the time to step aside. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0", Units = "s"))
	float HoldAimTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0", Units = "s"))
	float ExtendTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0", Units = "s"))
	float RetractTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0", Units = "cm"))
	float TipRadius = 0.f;

	/** Physical damage at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie Sting", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** The strike among Abilities: the one from a neck or the one of a loose parasite; null: there is none. */
	static const UEnemyTieStingAbility* Find(const UEnemyAbilitiesComponent& Abilities, bool bHosted);

	/** Only a player it is after, with nothing between them but its own worker. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	/** What the tip meets on its way from Reach to NewReach. */
	void MoveTip(AEnemyTieParasite& Parasite, float NewReach);
	void Hurt(AEnemyTieParasite& Parasite, AActor& Player, const FHitResult& Hit) const;

	float Elapsed = 0.f;
	float Reach = 0.f;
	bool bOut = false;
	/** It met something: the rest of the way it hurts nobody. */
	bool bSpent = false;
	FVector Direction = FVector::ForwardVector;
	/** How far the strike goes, cm: to where the target was when it stopped aiming. */
	float Way = 0.f;
};
