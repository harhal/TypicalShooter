// Inventory screen, character stats (MVP, InventoryUI R-S5): what the stats model exposes. Implemented by
// UCharacterStatsStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Health_Model.h"
#include "UObject/Interface.h"
#include "CharacterStats_Model.generated.h"

/** Everything the stats panel shows. Health.Max 0 = no character. */
struct FCharacterSheet
{
	FHudHealth Health;
	/** Points. */
	float Armor = 0.f;
};

DECLARE_MULTICAST_DELEGATE(FCharacterSheetChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCharacterStats_Model : public UInterface
{
	GENERATED_BODY()
};

class ICharacterStats_Model
{
	GENERATED_BODY()
public:
	virtual FCharacterSheet GetCharacterSheet() const = 0;
	/** Fires when the health or the armor changes (server and clients). */
	virtual FCharacterSheetChangedDelegate& GetCharacterSheetChangedDelegate() = 0;
};
