#include "UI/ItemGrid/ItemPortArrows.h"

#include "ItemBuild/ItemBuildTags.h"

void FItemPortArrows::SetDisplay(const FItemGridDisplay& Display)
{
	const TArray<FItemPortArrow> Old = MoveTemp(Arrows);
	Arrows.Reset();
	for (const FItemCellDisplay& Cell : Display.Cells)
	{
		for (const FItemPortDisplay& Port : Cell.Ports)
		{
			if (!Port.Takes.MatchesTag(ItemBuildTags::Item_Role)) // what a port holds for an ability is no upgrade
			{
				continue;
			}
			FItemPortArrow& Arrow = Arrows.Add_GetRef({ Cell.Item, Cell.Location, Port.Face, Port.Takes, Port.bConnected, Cell.bIdle });
			const FItemPortArrow* Before = Old.FindByPredicate([&Arrow](const FItemPortArrow& Each)
			{
				return Each.Base == Arrow.Base && Each.Location == Arrow.Location && Each.Face == Arrow.Face && Each.Takes == Arrow.Takes;
			});
			Arrow.Extension = Before ? Before->Extension : bShown || !Arrow.bOut ? 0.f : 1.f;
		}
	}
	bShown |= !Display.Cells.IsEmpty();
}

bool FItemPortArrows::Advance(const float DeltaTime, const float Time)
{
	const float Way = Time > 0.f ? DeltaTime / Time : 1.f;
	for (FItemPortArrow& Arrow : Arrows)
	{
		Arrow.Extension = FMath::Clamp(Arrow.Extension + (Arrow.bOut ? Way : -Way), 0.f, 1.f);
	}
	return IsMoving();
}

bool FItemPortArrows::IsMoving() const
{
	return Arrows.ContainsByPredicate([](const FItemPortArrow& Arrow) { return Arrow.Extension != (Arrow.bOut ? 1.f : 0.f); });
}
