// The ports of an item in its editor: which ports are shown - the item's own or one of its loot layouts - and the hexagon; a click on
// a face offers what the port may take.

#pragma once

#include "CoreMinimal.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Widgets/SCompoundWidget.h"

class FMenuBuilder;
class UItemDefinition;
class UTexture2D;

class TYPICALSHOOTEREDITOR_API SItemPortsPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemPortsPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UItemDefinition* InItem);

	/** The shown loot layout, INDEX_NONE = the item's own ports. */
	int32 GetLayout() const;
	void SetLayout(int32 InLayout);
	/** Changes a port of the shown ones, see ItemPortsEdit::SetPort. */
	bool SetPort(EHexFace Face, const FGameplayTag& Takes);

private:
	TArray<FItemPort> GetPorts() const;
	UTexture2D* GetIcon() const;
	FText GetHint() const;
	static FText GetLayoutName(int32 InLayout);
	TSharedRef<SWidget> MakeLayoutMenu();
	void OpenPortMenu(EHexFace Face);
	void AddPortEntry(FMenuBuilder& Menu, EHexFace Face, const FGameplayTag& Takes, const FText& Name);

	TWeakObjectPtr<UItemDefinition> Item;
	int32 Layout = INDEX_NONE;
};
