#include "Shield/ShieldCoolingAbility.h"

#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"

int32 UShieldCoolingAbility::FindSlot(const AActor& Avatar) const
{
	const UItemBuildComponent* Builds = Avatar.FindComponentByClass<UItemBuildComponent>();
	const int32 ShieldSlot = Builds ? Builds->FindSlot(ItemBuildTags::Item_Role_Shield) : INDEX_NONE;
	const FItemSlotBuild* Build = Builds ? Builds->GetSlotBuild(ShieldSlot) : nullptr;
	return Build && Build->GetBase() ? ShieldSlot : INDEX_NONE;
}
