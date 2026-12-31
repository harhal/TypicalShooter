#include "UI/ItemGrid/ItemGridFeed.h"

#include "InventoryComponent.h"
#include "ItemBuild/ItemBuildComponent.h"

FItemGridFeed::FItemGridFeed(TFunction<void()> InOnChanged)
	: OnChanged(MoveTemp(InOnChanged))
{
}

FItemGridFeed::~FItemGridFeed()
{
	Follow(nullptr);
}

UItemBuildComponent* FItemGridFeed::FindBuilds(const UInventoryComponent& Inventory)
{
	TArray<UItemBuildComponent*> Found;
	if (const AActor* Owner = Inventory.GetOwner())
	{
		Owner->GetComponents(Found);
	}
	UItemBuildComponent* const* Match = Found.FindByPredicate([&Inventory](const UItemBuildComponent* Each) { return Each->GetInventory() == &Inventory; });
	return Match ? *Match : nullptr;
}

void FItemGridFeed::Follow(UInventoryComponent* InInventory)
{
	if (UItemBuildComponent* Old = Builds.Get())
	{
		Old->GetBuildsChangedDelegate().Remove(Handle);
	}
	else if (UInventoryComponent* OldInventory = Inventory.Get())
	{
		OldInventory->GetLayoutChangedDelegate().Remove(Handle);
	}
	Handle.Reset();
	Inventory = InInventory;
	Builds = InInventory ? FindBuilds(*InInventory) : nullptr;
	if (UItemBuildComponent* New = Builds.Get())
	{
		Handle = New->GetBuildsChangedDelegate().AddLambda([this](UItemBuildComponent*) { OnChanged(); });
	}
	else if (InInventory)
	{
		Handle = InInventory->GetLayoutChangedDelegate().AddLambda([this](UInventoryComponent*, const FInventoryLayoutChange&) { OnChanged(); });
	}
}

FItemGridDisplay FItemGridFeed::Get() const
{
	const UInventoryComponent* Shown = Inventory.Get();
	return Shown ? ItemGridDisplay::Build(Shown->GetPlacedItems(), Builds.Get()) : FItemGridDisplay();
}
