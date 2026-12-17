// Inventory screen, character stats (MVP): the view the stats presenter pushes into. Implemented by SCharacterStatsPanel.

#pragma once

#include "CoreMinimal.h"
#include "UI/CharacterSheet/CharacterStats_Model.h"

class TYPICALSHOOTER_API ICharacterStats_View
{
public:
	virtual ~ICharacterStats_View() = default;

	virtual void SetCharacterSheet(const FCharacterSheet& Sheet) = 0;
};
