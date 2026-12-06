// Combat HUD, health counter (MVP): what a health model exposes to the HUD. Implemented by UHealthComponent.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Health_Model.generated.h"

/** Health shown by the HUD; Max 0 = nothing to show. */
struct FHudHealth
{
	float Health = 0.f;
	float Max = 0.f;
};

DECLARE_MULTICAST_DELEGATE(FHudHealthChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UHealth_Model : public UInterface
{
	GENERATED_BODY()
};

class IHealth_Model
{
	GENERATED_BODY()
public:
	virtual FHudHealth GetHudHealth() const = 0;
	/** Fires when health or max health changes (server and clients). */
	virtual FHudHealthChangedDelegate& GetHudHealthChangedDelegate() = 0;
};
