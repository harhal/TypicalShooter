#include "Shop/JunkPrice.h"

#include "InventoryItem.h"
#include "Items/ItemTags.h"
#include "Shop/ShopSettings.h"

namespace JunkPriceImpl
{
	/** Units needed of every kind, in the order of the price; amounts of one kind add up. */
	TArray<FJunkAmount> GetNeeded(const TArray<FJunkAmount>& Price)
	{
		TArray<FJunkAmount> Needed;
		for (const FJunkAmount& Amount : Price)
		{
			if (Amount.Count <= 0)
			{
				continue;
			}
			if (FJunkAmount* Same = Needed.FindByPredicate([&Amount](const FJunkAmount& Each) { return Each.Kind == Amount.Kind; }))
			{
				Same->Count += Amount.Count;
			}
			else
			{
				Needed.Add(Amount);
			}
		}
		return Needed;
	}
}

TArray<UInventoryItem*> JunkPrice::PickPayment(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	TArray<FJunkAmount> Needed = JunkPriceImpl::GetNeeded(Price);
	TArray<UInventoryItem*> Payment;
	for (UInventoryItem* Item : Items)
	{
		FJunkAmount* Amount = Needed.FindByPredicate([Item](const FJunkAmount& Each) { return ItemTags::Has(Item, Each.Kind); });
		for (int32 Units = Amount ? FMath::Min(Item->GetItemCount(), Amount->Count) : 0; Units > 0; --Units)
		{
			--Amount->Count;
			Payment.Add(Item);
		}
	}
	const bool bPaid = !Needed.ContainsByPredicate([](const FJunkAmount& Left) { return Left.Count > 0; });
	return bPaid ? Payment : TArray<UInventoryItem*>();
}

bool JunkPrice::CanPay(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	return JunkPriceImpl::GetNeeded(Price).IsEmpty() || !PickPayment(Price, Items).IsEmpty();
}

FText JunkPrice::DescribeProgress(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	TArray<FText> Parts;
	for (const FJunkAmount& Amount : JunkPriceImpl::GetNeeded(Price))
	{
		int32 Held = 0;
		for (const UInventoryItem* Item : Items)
		{
			Held += ItemTags::Has(Item, Amount.Kind) ? Item->GetItemCount() : 0;
		}
		Parts.Add(FText::Format(GetDefault<UShopSettings>()->ProgressFormat, JunkItems::GetKindName(Amount.Kind), FText::AsNumber(Held),
			FText::AsNumber(Amount.Count)));
	}
	return FText::Join(GetDefault<UShopSettings>()->Separator, Parts);
}

FText JunkPrice::Describe(const TArray<FJunkAmount>& Price)
{
	TArray<FText> Parts;
	for (const FJunkAmount& Amount : Price)
	{
		if (Amount.Count > 0)
		{
			Parts.Add(FText::Format(GetDefault<UShopSettings>()->AmountFormat, FText::AsNumber(Amount.Count), JunkItems::GetKindName(Amount.Kind)));
		}
	}
	return FText::Join(GetDefault<UShopSettings>()->Separator, Parts);
}
