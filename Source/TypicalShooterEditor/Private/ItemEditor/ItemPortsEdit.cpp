#include "ItemEditor/ItemPortsEdit.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "Items/ItemTags.h"
#include "Loot/LootVarietyFragment.h"
#include "ScopedTransaction.h"

namespace ItemPortsEditPrivate
{
	/** The port with what it takes replaced. */
	FItemPort Take(FItemPort Port, const FGameplayTag& Takes)
	{
		const bool bResource = Takes.MatchesTag(ItemTags::Item_Kind);
		Port.Resource = bResource ? Takes : FGameplayTag();
		Port.Role = bResource ? FGameplayTag() : Takes;
		return Port;
	}

	bool IsSame(const FItemPort& Port, const FGameplayTag& Takes)
	{
		return (Port.Resource.IsValid() ? Port.Resource : Port.Role) == Takes;
	}
}

const TArray<FItemPort>* ItemPortsEdit::Find(const UItemDefinition& Item, const int32 Layout)
{
	const FItemBuild_ItemFragment* Build = Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
	if (!Build || Layout == INDEX_NONE)
	{
		return Build ? &Build->Ports : nullptr;
	}
	const FLootVariety_ItemFragment* Variety = Item.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>();
	return Variety && Variety->PortLayouts.IsValidIndex(Layout) ? &Variety->PortLayouts[Layout].Ports : nullptr;
}

int32 ItemPortsEdit::GetLayoutCount(const UItemDefinition& Item)
{
	const FLootVariety_ItemFragment* Variety = Item.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>();
	return Variety ? Variety->PortLayouts.Num() : 0;
}

bool ItemPortsEdit::SetPort(UItemDefinition& Item, const int32 Layout, const EHexFace Face, const FGameplayTag& Takes)
{
	using namespace ItemPortsEditPrivate;
	const TArray<FItemPort>* Found = Find(Item, Layout);
	const int32 Index = Found ? Found->IndexOfByPredicate([Face](const FItemPort& Port) { return Port.Face == Face; }) : INDEX_NONE;
	const bool bHasPort = Index != INDEX_NONE;
	if (!Found || (bHasPort ? IsSame((*Found)[Index], Takes) : !Takes.IsValid()))
	{
		return false;
	}
	const FScopedTransaction Transaction(UItemEditorSettings::GetText(EItemEditorText::SetPortUndo));
	Item.Modify();
	TArray<FItemPort>& Ports = const_cast<TArray<FItemPort>&>(*Found); // Item itself is not const
	if (!Takes.IsValid())
	{
		Ports.RemoveAt(Index);
	}
	else if (bHasPort)
	{
		Ports[Index] = Take(Ports[Index], Takes);
	}
	else
	{
		FItemPort Port;
		Port.Face = Face;
		Ports.Add(Take(Port, Takes));
	}
	Item.PostEditChange();
	return true;
}
