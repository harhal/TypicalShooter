#include "Shop/JunkItems.h"

#include "Shop/ShopSettings.h"

FText JunkItems::GetKindName(const FGameplayTag& Kind)
{
	return GetDefault<UShopSettings>()->KindNames.FindRef(Kind);
}
