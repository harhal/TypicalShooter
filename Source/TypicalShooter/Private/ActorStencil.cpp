#include "ActorStencil.h"

#include "Components/PrimitiveComponent.h"
#include "Components/ShapeComponent.h"
#include "GameFramework/Actor.h"

void ActorStencil::Set(const AActor& Actor, const int32 Value)
{
	Actor.ForEachComponent<UPrimitiveComponent>(false, [Value](UPrimitiveComponent* Primitive)
	{
		if (!Primitive->IsA<UShapeComponent>())
		{
			Primitive->SetRenderCustomDepth(Value != 0);
			Primitive->SetCustomDepthStencilValue(Value);
		}
	});
}
