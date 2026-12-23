// Rows of the character stats panel (InventoryUI R-S5): groups, names and formatted values.

#pragma once

#include "CoreMinimal.h"
#include "UI/CharacterSheet/CharacterStats_Model.h"

struct FCharacterSheetRow
{
	FText Name;
	FText Value;
	/** No bonus: drawn dimmed. */
	bool bZero = false;
};

struct FCharacterSheetGroup
{
	FText Title;
	TArray<FCharacterSheetRow> Rows;
};

namespace CharacterSheetRows
{
	/** The groups of UInventoryUISettings::StatGroups: general (with health), weapon, grenade, shield. */
	TYPICALSHOOTER_API TArray<FCharacterSheetGroup> Build(const FCharacterSheet& Sheet);

	/** "+15%"; a cooldown bonus makes the cooldown shorter: "-10%"; armor: "50 (-33% dmg)". */
	TYPICALSHOOTER_API FText FormatStat(ECharacterStat Stat, float Value);
}
