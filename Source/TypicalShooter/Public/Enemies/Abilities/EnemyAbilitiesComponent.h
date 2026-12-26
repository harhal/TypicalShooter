// What an enemy can do besides shooting (enemy behaviour trees R4): grants its abilities on the server and uses them by
// tag. The behaviour tree's nodes, the coordinator and the enemy's interruptions (stagger, death) all go through it.

#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "EnemyAbilitiesComponent.generated.h"

class UAbilitySystemComponent;
class UEnemyAbility;

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyAbilitiesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Granted when the enemy begins play; the behaviour tree uses them by their asset tags. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilities")
	TArray<TSubclassOf<UEnemyAbility>> Abilities;

	/** Server: after the enemy's ability system is ready. */
	void Grant();

	/** Its instance of the granted ability with Tag; null: it has none. */
	UFUNCTION(BlueprintPure, Category = "Abilities")
	UEnemyAbility* Find(FGameplayTag Tag) const;

	/** Not used now, not cooling down, nothing blocks it, and it reaches Target. */
	UFUNCTION(BlueprintPure, Category = "Abilities")
	bool CanUse(FGameplayTag Tag, const AActor* Target) const;

	/** Server: starts it against Target; false: it could not (CanUse). */
	UFUNCTION(BlueprintCallable, Category = "Abilities")
	bool Use(FGameplayTag Tag, AActor* Target);

	UFUNCTION(BlueprintPure, Category = "Abilities")
	bool IsUsing(FGameplayTag Tag) const;

	/** Server: breaks its use. */
	UFUNCTION(BlueprintCallable, Category = "Abilities")
	void Cancel(FGameplayTag Tag);

	/** Server: breaks whatever is in use and can be broken. */
	void CancelAll();

	/** Server: ends whatever is in use, the enemy is dead. */
	void EndAll();

	/** Server, every frame: lets what is in use go on. */
	void TickUses(float DeltaSeconds);

	/** One of its attacks reaches Target (whether or not it is ready). */
	bool HasAttackReaching(const AActor* Target) const;

	/** Something in use keeps the enemy standing. */
	bool IsStandingStill() const;

private:
	UAbilitySystemComponent* GetGas() const;
	TArray<UEnemyAbility*> GetGranted() const;
};
