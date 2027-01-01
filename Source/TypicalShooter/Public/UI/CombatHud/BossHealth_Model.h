// Combat HUD, boss health bar (MVP; BossCentaur R27): the boss the team fights now. Implemented by UBossStatusSubsystem.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Health_Model.h"
#include "UI/CombatHud/Stun_Model.h"
#include "UObject/Interface.h"
#include "BossHealth_Model.generated.h"

/** What the bar shows; without a max health there is no boss. */
struct FHudBoss
{
	FText Name;
	FHudHealth Health;
	FHudStun Stun;
	/** Shares of the full health at which its next phases begin, in order. */
	TArray<float> PhaseMarks;
	/** How many of them are behind. */
	int32 PhasesBegun = 0;

	bool IsFighting() const { return Health.Max > 0.f && Health.Health > 0.f; }
};

DECLARE_MULTICAST_DELEGATE(FHudBossChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBossHealth_Model : public UInterface
{
	GENERATED_BODY()
};

class IBossHealth_Model
{
	GENERATED_BODY()
public:
	virtual const FHudBoss& GetHudBoss() const = 0;
	/** Fires when a boss comes, changes and goes (server and clients). */
	virtual FHudBossChangedDelegate& GetHudBossChangedDelegate() = 0;
};
