#include "Interaction/InteractionHighlight.h"

#include "ActorStencil.h"
#include "GameFramework/Actor.h"

void InteractionHighlight::Apply(AActor* Actor, const bool bHighlighted)
{
	if (IsValid(Actor))
	{
		ActorStencil::Set(*Actor, bHighlighted ? StencilValue : 0);
	}
}
