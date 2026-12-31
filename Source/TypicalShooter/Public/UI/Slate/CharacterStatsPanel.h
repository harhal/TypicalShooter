// Character stats panel of the inventory screen (ICharacterStats_View, InventoryUI R-S5): a title and name / value rows,
// empty values dimmed.

#pragma once

#include "CoreMinimal.h"
#include "UI/CharacterSheet/CharacterSheetRows.h"
#include "UI/CharacterSheet/CharacterStats_View.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

class TYPICALSHOOTER_API SCharacterStatsPanel : public SCompoundWidget, public ICharacterStats_View
{
public:
	SLATE_BEGIN_ARGS(SCharacterStatsPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetCharacterSheet(const FCharacterSheet& Sheet) override;

	const TArray<FCharacterSheetRow>& GetRows() const { return Rows; }

private:
	void AddRow(const FCharacterSheetRow& Row) const;

	TArray<FCharacterSheetRow> Rows;
	TSharedPtr<SVerticalBox> Box;
};
