// The boss the team fights (BossCentaur R27), on every machine: a boss reports here, the HUD follows it. Dead or gone, it is
// forgotten. Knows nothing about enemies: a boss is any actor.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UI/CombatHud/BossHealth_Model.h"
#include "BossStatusSubsystem.generated.h"

UCLASS()
class TYPICALSHOOTER_API UBossStatusSubsystem : public UWorldSubsystem, public IBossHealth_Model
{
	GENERATED_BODY()

public:
	/** Status that is no longer fighting forgets the boss. */
	void Report(const AActor& InBoss, const FHudBoss& Status);
	void Forget(const AActor& InBoss);

	virtual const FHudBoss& GetHudBoss() const override { return Shown; }
	virtual FHudBossChangedDelegate& GetHudBossChangedDelegate() override { return BossChanged; }

private:
	TWeakObjectPtr<const AActor> Boss;
	FHudBoss Shown;
	FHudBossChangedDelegate BossChanged;
};
