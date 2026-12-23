#include "LevelGen/Tiles/LevelTileVariantComponent.h"

#include "LevelGen/Tiles/LevelTileParts.h"

void ULevelTileVariantComponent::Show(const AActor& Actor, const ELevelTileVariant Variant)
{
	TInlineComponentArray<ULevelTileVariantComponent*> Groups(&Actor);
	const bool bHasVariant = Groups.ContainsByPredicate([Variant](const ULevelTileVariantComponent* Group) { return Group->Variant == Variant; });
	const ELevelTileVariant Shown = bHasVariant ? Variant : ELevelTileVariant::Default;
	for (const ULevelTileVariantComponent* Group : Groups)
	{
		LevelTileParts::SetShown(*Group, Group->Variant == Shown);
	}
}
