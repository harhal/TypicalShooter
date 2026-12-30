#include "NeoPlasma/NeoPlasmaTriggerComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Shooting/ShotDamage.h"

void UNeoPlasmaTriggerComponent::ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	if (GetOwner()->HasAuthority() && Damage.GetTotal() > 0.f)
	{
		// A shot strikes a component, a blast only the actor.
		Triggered.ExecuteIfBound(Damage.Instigator.Get(), Damage.GetTotal(), Hit.GetComponent() == nullptr);
	}
}
