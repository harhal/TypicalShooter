// Combat HUD, key card icon (MVP): whether the team has the level's key card (BossArena R10). Implemented by
// UKeyCardStatusSubsystem.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "KeyCard_Model.generated.h"

DECLARE_MULTICAST_DELEGATE(FHudKeyCardChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UKeyCard_Model : public UInterface
{
	GENERATED_BODY()
};

class IKeyCard_Model
{
	GENERATED_BODY()
public:
	virtual bool HasKeyCard() const = 0;
	/** Fires when the card is taken and when it goes with its level (server and clients). */
	virtual FHudKeyCardChangedDelegate& GetKeyCardChangedDelegate() = 0;
};
