// The window of an item asset (ItemUpgrades R31-R33): a hexagon with the item's ports, all its data, what is wrong with it and the bench.

#pragma once

#include "CoreMinimal.h"
#include "EditorUndoClient.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Toolkits/AssetEditorToolkit.h"

class IDetailsView;
class SItemBenchPanel;
class SItemPortsPanel;
class SItemProblemList;
class UItemDefinition;

class TYPICALSHOOTEREDITOR_API FItemEditorToolkit : public FAssetEditorToolkit, public FSelfRegisteringEditorUndoClient
{
public:
	virtual ~FItemEditorToolkit() override;

	void InitEditor(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UItemDefinition* InItem);

	UItemDefinition* GetItem() const { return Item.Get(); }
	TSharedPtr<SItemPortsPanel> GetPortsPanel() const { return Ports; }
	TSharedPtr<SItemBenchPanel> GetBenchPanel() const { return Bench; }
	/** Rows in the list of problems. */
	int32 GetShownProblemCount() const;

	// FAssetEditorToolkit
	virtual FName GetToolkitFName() const override { return UItemEditorSettings::Get().Toolkit; }
	virtual FText GetBaseToolkitName() const override { return UItemEditorSettings::GetText(EItemEditorText::Title); }
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual FString GetWorldCentricTabPrefix() const override { return GetBaseToolkitName().ToString(); }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return UItemEditorSettings::Get().AssetColor; }

	// FEditorUndoClient
	virtual void PostUndo(bool bSuccess) override { Refresh(); }
	virtual void PostRedo(bool bSuccess) override { Refresh(); }

private:
	static TSharedRef<FTabManager::FLayout> MakeLayout();
	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	void Refresh();

	TWeakObjectPtr<UItemDefinition> Item;
	TSharedPtr<SItemPortsPanel> Ports;
	TSharedPtr<SItemBenchPanel> Bench;
	TSharedPtr<SItemProblemList> Problems;
	TSharedPtr<IDetailsView> Details;
};
