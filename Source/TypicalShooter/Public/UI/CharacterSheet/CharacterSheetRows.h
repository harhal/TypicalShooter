// Rows of the character stats panel (InventoryUI R-S5): names and formatted values.

#pragma once

#include "CoreMinimal.h"
#include "UI/CharacterSheet/CharacterStats_Model.h"

struct FCharacterSheetRow
{
	FText Name;
	FText Value;
	/** Nothing there: drawn dimmed. */
	bool bZero = false;
};

namespace CharacterSheetRows
{
	/** Health, then armor: "50 (-33% dmg)". */
	TYPICALSHOOTER_API TArray<FCharacterSheetRow> Build(const FCharacterSheet& Sheet);
}
