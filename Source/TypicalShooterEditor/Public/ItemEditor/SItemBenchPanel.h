// The bench in the item editor's window: the settings of the copies, the cells around the slot, the count.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InputCoreTypes.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class FMenuBuilder;
class UItemBench;
class UItemDefinition;
class UTexture2D;

class TYPICALSHOOTEREDITOR_API SItemBenchPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemBenchPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UItemDefinition* InItem);

	UItemBench& GetBench() const { return *Bench; }

private:
	TSharedRef<SWidget> MakeSettings() const;
	TSharedRef<SWidget> MakeGrid();
	TSharedRef<SWidget> MakeCell(const FHhAxialCoord& Location);

	/** As they face after the turn. */
	TArray<FItemPort> GetPorts(FHhAxialCoord Location) const;
	UTexture2D* GetIcon(FHhAxialCoord Location) const;
	float GetStrength(FHhAxialCoord Location) const;

	void HandleCellClicked(FKey Button, FHhAxialCoord Location);
	void OpenMenu(const FHhAxialCoord& Location);
	void AddPutEntry(FMenuBuilder& Menu, const FHhAxialCoord& Location, const UItemDefinition& Definition, const FText& Name);

	TWeakObjectPtr<UItemDefinition> Item;
	TStrongObjectPtr<UItemBench> Bench;
};
