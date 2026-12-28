#include "ItemBuild/ItemBuildFragment.h"

const FItemOwnProperty* FItemBase_ItemFragment::FindProperty(const FGameplayTag& Property) const
{
	return Properties.FindByPredicate([&Property](const FItemOwnProperty& Own) { return Own.Property == Property; });
}

const FItemPort* FItemBase_ItemFragment::FindPort(const EHexFace Face, const int32 Rotation) const
{
	return Ports.FindByPredicate([Face, Rotation](const FItemPort& Port) { return Port.GetFace(Rotation) == Face; });
}
