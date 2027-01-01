#include "Scrap/ScrapPile.h"

#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Scrap/ScrapPileShape.h"

AScrapPile::AScrapPile()
{
	bReplicates = true;
	Pieces = CreateDefaultSubobject<UScrapPiecesComponent>(TEXT("Pieces"));
	SetRootComponent(Pieces);
}

void AScrapPile::Add(const float Amount, const FScrapSource& Source)
{
	SetHeld(Held.Amount + Amount, Source);
}

float AScrapPile::Take(const float Wanted)
{
	const float Taken = FMath::Clamp(Wanted, 0.f, Held.Amount);
	SetHeld(Held.Amount - Taken, Held.LastSource);
	if (Held.Amount <= UE_KINDA_SMALL_NUMBER)
	{
		Destroy();
	}
	return Taken;
}

void AScrapPile::SetHeld(const float Amount, const FScrapSource& Source)
{
	Held.Amount = FMath::Clamp(Amount, 0.f, 1.f);
	Held.LastSource = Source;
	OnRep_Held();
	ForceNetUpdate();
}

void AScrapPile::OnRep_Held()
{
	Pieces->Show(Held.Amount, Held.LastSource);
}

void AScrapPile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AScrapPile, Held);
}

#if WITH_EDITOR
EDataValidationResult AScrapPile::IsDataValid(FDataValidationContext& Context) const
{
	if (!Pieces->Shape)
	{
		Context.AddError(INVTEXT("The pile is not seen: Pieces -> Shape."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
