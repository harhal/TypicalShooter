#include "Enemies/Types/TieHostComponent.h"

#include "Animation/DeathRagdoll.h"
#include "Engine/HitResult.h"
#include "Materialization/MaterializationComponent.h"
#include "OfficeWorkers/OfficeWorker.h"

UTieHostComponent& UTieHostComponent::PutOn(AOfficeWorker& Worker)
{
	UTieHostComponent* Component = NewObject<UTieHostComponent>(&Worker);
	Component->RegisterComponent();
	return *Component;
}

bool UTieHostComponent::IsProtected() const
{
	return GetOwner<AOfficeWorker>()->GetMaterialization()->GetPass() != EMaterializationPass::None;
}

void UTieHostComponent::ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	if (IsProtected())
	{
		GetOwner<AOfficeWorker>()->GetMaterialization()->MulticastHitBlocked(Hit.ImpactPoint, DeathRagdoll::PushDirection(Hit));
		return;
	}
	Hurt.ExecuteIfBound(Damage);
}

void UTieHostComponent::ReceivePush(const FPush& Push)
{
	if (!IsProtected())
	{
		Pushed.ExecuteIfBound(Push);
	}
}
