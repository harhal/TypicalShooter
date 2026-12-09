#include "Shop/JunkItems.h"

#include "InventoryItem.h"
#include "UI/Style/ItemIcons.h"

#define LOCTEXT_NAMESPACE "JunkItems"

namespace JunkItemsImpl
{
	FText GetItemName(const EJunkKind Kind)
	{
		switch (Kind)
		{
		case EJunkKind::Sulfur: return LOCTEXT("SulfurName", "Sulfur Lump");
		case EJunkKind::Gossip: return LOCTEXT("GossipName", "Whispered Gossip");
		default: return LOCTEXT("ScrapName", "Scrap Metal");
		}
	}
}

FInventoryItemManifest JunkItems::Make(const EJunkKind Kind)
{
	FJunk_ItemFragment Junk;
	Junk.Kind = Kind;
	FInfo_ItemFragment Info;
	Info.DisplayName = JunkItemsImpl::GetItemName(Kind);
	Info.Description = FText::Format(LOCTEXT("Description", "Junk: {0}. Worthless, except at a shop."), GetKindName(Kind));
	Info.Icon = ItemIcons::Find(ItemIcons::ForName(Info.DisplayName.ToString()));
	FInventoryItemManifest Manifest;
	Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
	Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FJunk_ItemFragment>(Junk));
	return Manifest;
}

FText JunkItems::GetKindName(const EJunkKind Kind)
{
	switch (Kind)
	{
	case EJunkKind::Sulfur: return LOCTEXT("Sulfur", "Sulfur");
	case EJunkKind::Gossip: return LOCTEXT("Gossip", "Gossip");
	default: return LOCTEXT("Scrap", "Scrap");
	}
}

TOptional<EJunkKind> JunkItems::GetKind(const UInventoryItem* Item)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FJunk_ItemFragment* Junk = Manifest ? Manifest->GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
	return Junk ? TOptional<EJunkKind>(Junk->Kind) : TOptional<EJunkKind>();
}

#undef LOCTEXT_NAMESPACE
