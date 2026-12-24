#include "LevelGen/Tiles/LevelTileParts.h"

#include "Components/PrimitiveComponent.h"

void LevelTileParts::ForEach(const USceneComponent& Group, TFunctionRef<void(UPrimitiveComponent& Part)> Visit)
{
	TArray<USceneComponent*> Children;
	Group.GetChildrenComponents(true, Children);
	for (USceneComponent* Child : Children)
	{
		if (UPrimitiveComponent* Part = Cast<UPrimitiveComponent>(Child))
		{
			Visit(*Part);
		}
	}
}

void LevelTileParts::SetShown(const USceneComponent& Group, const bool bShown)
{
	ForEach(Group, [bShown](UPrimitiveComponent& Part)
	{
		const UPrimitiveComponent* Template = CastChecked<UPrimitiveComponent>(Part.GetArchetype());
		Part.SetVisibility(bShown && Template->GetVisibleFlag());
		Part.SetCollisionEnabled(bShown ? Template->BodyInstance.GetCollisionEnabled(false) : ECollisionEnabled::NoCollision);
	});
}
