// The enemies of the world for the bars over them (push and stun R19), on every machine: an enemy reports itself, its health is
// followed by its own model (IHealth_Model), its stun by another (IStun_Model), if it has one. Knows nothing about enemies: one is any actor. A boss has a bar of his own instead.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UI/CombatHud/EnemyBars_Model.h"
#include "EnemyBarsSubsystem.generated.h"

UCLASS()
class TYPICALSHOOTER_API UEnemyBarsSubsystem : public UWorldSubsystem, public IEnemyBars_Model
{
	GENERATED_BODY()

public:
	void Track(const AActor& Enemy);
	void Forget(const AActor& Enemy);

	virtual const TArray<FHudEnemy>& GetHudEnemies() const override { return Enemies; }
	virtual FHudEnemiesChangedDelegate& GetHudEnemiesChangedDelegate() override { return ChangedDelegate; }

private:
	void HandleHealthChanged(TWeakObjectPtr<const AActor> Enemy);
	void HandleStunChanged(TWeakObjectPtr<const AActor> Enemy);
	FHudEnemy* Find(const AActor* Enemy);

	TArray<FHudEnemy> Enemies;
	FHudEnemiesChangedDelegate ChangedDelegate;
};
