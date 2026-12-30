#include "Shop/JunkPrice.h"

#include "InventoryItem.h"
#include "Shop/ShopSettings.h"

namespace JunkPriceImpl
{
	/** Units needed of every kind, by kind index. */
	TStaticArray<int32, JunkItems::KindCount> GetNeeded(const TArray<FJunkAmount>& Price)
	{
		TStaticArray<int32, JunkItems::KindCount> Needed(InPlace, 0);
		for (const FJunkAmount& Amount : Price)
		{
			Needed[static_cast<int32>(Amount.Kind)] += FMath::Max(0, Amount.Count);
		}
		return Needed;
	}
}

TArray<UInventoryItem*> JunkPrice::PickPayment(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	TStaticArray<int32, JunkItems::KindCount> Needed = JunkPriceImpl::GetNeeded(Price);
	TArray<UInventoryItem*> Payment;
	for (UInventoryItem* Item : Items)
	{
		const TOptional<EJunkKind> Kind = JunkItems::GetKind(Item);
		for (int32 Units = Kind ? Item->GetItemCount() : 0; Units > 0 && Needed[static_cast<int32>(*Kind)] > 0; --Units)
		{
			--Needed[static_cast<int32>(*Kind)];
			Payment.Add(Item);
		}
	}
	for (const int32 Left : Needed)
	{
		if (Left > 0)
		{
			return {};
		}
	}
	return Payment;
}

bool JunkPrice::CanPay(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	const TStaticArray<int32, JunkItems::KindCount> Needed = JunkPriceImpl::GetNeeded(Price);
	int32 Total = 0;
	for (const int32 Count : Needed)
	{
		Total += Count;
	}
	return PickPayment(Price, Items).Num() == Total;
}

FText JunkPrice::DescribeProgress(const TArray<FJunkAmount>& Price, const TArray<UInventoryItem*>& Items)
{
	const TStaticArray<int32, JunkItems::KindCount> Needed = JunkPriceImpl::GetNeeded(Price);
	TStaticArray<int32, JunkItems::KindCount> Held(InPlace, 0);
	for (const UInventoryItem* Item : Items)
	{
		if (const TOptional<EJunkKind> Kind = JunkItems::GetKind(Item))
		{
			Held[static_cast<int32>(*Kind)] += Item->GetItemCount();
		}
	}
	TArray<FText> Parts;
	TSet<EJunkKind> Listed;
	for (const FJunkAmount& Amount : Price)
	{
		const int32 Kind = static_cast<int32>(Amount.Kind);
		if (Needed[Kind] > 0 && !Listed.Contains(Amount.Kind))
		{
			Listed.Add(Amount.Kind);
			Parts.Add(FText::Format(GetDefault<UShopSettings>()->ProgressFormat, JunkItems::GetKindName(Amount.Kind), FText::AsNumber(Held[Kind]),
				FText::AsNumber(Needed[Kind])));
		}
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
