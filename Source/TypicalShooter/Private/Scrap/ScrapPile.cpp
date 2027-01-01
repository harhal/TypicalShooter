#include "Scrap/ScrapPile.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Misc/DataValidation.h"

AScrapPile::AScrapPile()
{
	bReplicates = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	// Nobody trips over it, shots pass through it.
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Body->SetCanEverAffectNavigation(false);
}

#if WITH_EDITOR
EDataValidationResult AScrapPile::IsDataValid(FDataValidationContext& Context) const
{
	if (!Body->GetStaticMesh())
	{
		Context.AddError(INVTEXT("The pile is not seen: Body -> Static Mesh."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
