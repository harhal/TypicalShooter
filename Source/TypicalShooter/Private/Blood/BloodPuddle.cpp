#include "Blood/BloodPuddle.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"

ABloodPuddle::ABloodPuddle()
{
	bReplicates = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Spread = CreateDefaultSubobject<USceneComponent>(TEXT("Spread"));
	Spread->SetupAttachment(GetRootComponent());
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Spread);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Body->SetCanEverAffectNavigation(false);
}

void ABloodPuddle::SetPortions(const float InPortions)
{
	Portions = FMath::Clamp(InPortions, 0.f, 1.f);
	OnRep_Portions();
	ForceNetUpdate();
}

float ABloodPuddle::Drink(const float Wanted)
{
	const float Taken = FMath::Clamp(Wanted, 0.f, Portions);
	SetPortions(Portions - Taken);
	if (Portions <= UE_KINDA_SMALL_NUMBER)
	{
		Destroy();
	}
	return Taken;
}

void ABloodPuddle::OnRep_Portions()
{
	// The area grows with the blood.
	const float Width = FMath::Sqrt(Portions);
	Spread->SetRelativeScale3D(FVector(Width, Width, 1.f));
}

void ABloodPuddle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABloodPuddle, Portions);
}

#if WITH_EDITOR
EDataValidationResult ABloodPuddle::IsDataValid(FDataValidationContext& Context) const
{
	if (!Body->GetStaticMesh())
	{
		Context.AddError(INVTEXT("The puddle is not seen: Body -> Static Mesh."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
