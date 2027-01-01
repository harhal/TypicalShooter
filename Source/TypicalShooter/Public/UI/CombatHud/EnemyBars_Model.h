// Combat HUD, bars over the enemies (MVP; push and stun R19): the enemies and their bars. Implemented by UEnemyBarsSubsystem.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/EnemyBars.h"
#include "UObject/Interface.h"
#include "EnemyBars_Model.generated.h"

struct FHudEnemy
{
	TWeakObjectPtr<const AActor> Actor;
	FEnemyBars Bars;
};

DECLARE_MULTICAST_DELEGATE(FHudEnemiesChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UEnemyBars_Model : public UInterface
{
	GENERATED_BODY()
};

class IEnemyBars_Model
{
	GENERATED_BODY()
public:
	virtual const TArray<FHudEnemy>& GetHudEnemies() const = 0;
	/** Fires when something happens to one of them (server and clients), not while bars fade by themselves. */
	virtual FHudEnemiesChangedDelegate& GetHudEnemiesChangedDelegate() = 0;
};
