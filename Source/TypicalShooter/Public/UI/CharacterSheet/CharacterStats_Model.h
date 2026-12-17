// Inventory screen, character stats (MVP, InventoryUI R-S5): what the stats model exposes. Implemented by
// UCharacterStatsStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "UI/CombatHud/Health_Model.h"
#include "UObject/Interface.h"
#include "CharacterStats_Model.generated.h"

/** Everything the stats panel shows. Health.Max 0 = no character. */
struct FCharacterSheet
{
	FHudHealth Health;
	/** By ECharacterStat. */
	TStaticArray<float, static_cast<int32>(ECharacterStat::Count)> Stats{InPlace, 0.f};

	float& operator[](const ECharacterStat Stat) { return Stats[static_cast<int32>(Stat)]; }
	float operator[](const ECharacterStat Stat) const { return Stats[static_cast<int32>(Stat)]; }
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
	/** Fires when the health or any stat changes (server and clients). */
	virtual FCharacterSheetChangedDelegate& GetCharacterSheetChangedDelegate() = 0;
};
