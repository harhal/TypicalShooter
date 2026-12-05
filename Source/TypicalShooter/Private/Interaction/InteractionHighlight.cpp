#include "Interaction/InteractionHighlight.h"

#include "Components/PrimitiveComponent.h"
#include "Components/ShapeComponent.h"
#include "GameFramework/Actor.h"

void InteractionHighlight::Apply(AActor* Actor, const bool bHighlighted)
{
	if (!IsValid(Actor))
	{
		return;
	}
	TArray<UPrimitiveComponent*> Primitives;
	Actor->GetComponents(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive->IsA<UShapeComponent>())
		{
			continue;
		}
		Primitive->SetRenderCustomDepth(bHighlighted);
		Primitive->SetCustomDepthStencilValue(bHighlighted ? StencilValue : 0);
	}
}
