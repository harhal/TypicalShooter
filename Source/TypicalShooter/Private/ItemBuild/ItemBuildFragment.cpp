#include "ItemBuild/ItemBuildFragment.h"

const FItemOwnProperty* FItemBuild_ItemFragment::FindProperty(const FGameplayTag& Property) const
{
	return Properties.FindByPredicate([&Property](const FItemOwnProperty& Own) { return Own.Property == Property; });
}

const FItemPort* FItemBuild_ItemFragment::FindPort(const EHexFace Face, const int32 Rotation) const
{
	return Ports.FindByPredicate([Face, Rotation](const FItemPort& Port) { return Port.GetFace(Rotation) == Face; });
}
