#include "ItemEditor/AssetDefinition_ItemDefinition.h"

#include "ItemEditor/ItemEditorSettings.h"
#include "ItemEditor/ItemEditorToolkit.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootItemTemplate.h"
#include "Toolkits/SimpleAssetEditor.h"

FText UAssetDefinition_ItemDefinition::GetAssetDisplayName() const
{
	return UItemEditorSettings::GetText(EItemEditorText::Asset);
}

TSoftClassPtr<UObject> UAssetDefinition_ItemDefinition::GetAssetClass() const
{
	return UItemDefinition::StaticClass();
}

FLinearColor UAssetDefinition_ItemDefinition::GetAssetColor() const
{
	return UItemEditorSettings::Get().AssetColor;
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_ItemDefinition::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = { FAssetCategoryPath(UItemEditorSettings::GetText(EItemEditorText::AssetCategory)) };
	return Categories;
}

EAssetCommandResult UAssetDefinition_ItemDefinition::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (UItemDefinition* Item : OpenArgs.LoadObjects<UItemDefinition>())
	{
		if (Item->IsA<ULootItemTemplate>()) // of the old power grid: it has no ports of roles
		{
			FSimpleAssetEditor::CreateEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Item);
			continue;
		}
		const TSharedRef<FItemEditorToolkit> Editor = MakeShared<FItemEditorToolkit>();
		Editor->InitEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Item);
	}
	return EAssetCommandResult::Handled;
}
