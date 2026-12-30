#include "NeoPlasma/NeoPlasmaContainer.h"

#include "Components/SphereComponent.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "NeoPlasma/NeoPlasmaTriggerComponent.h"
#include "Net/UnrealNetwork.h"

ANeoPlasmaContainer::ANeoPlasmaContainer()
{
	bReplicates = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(GetRootComponent());
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
	Trigger = CreateDefaultSubobject<UNeoPlasmaTriggerComponent>(TEXT("Trigger"));
}

void ANeoPlasmaContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ANeoPlasmaContainer, Battery);
}

void ANeoPlasmaContainer::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (HasAuthority())
	{
		Battery.Fill();
		Trigger->GetTriggered().BindUObject(this, &ANeoPlasmaContainer::HandleHit);
	}
}

void ANeoPlasmaContainer::BeginPlay()
{
	Super::BeginPlay();
	Show(true);
}

AActor* ANeoPlasmaContainer::TakeOut(const AActor& Taker)
{
	AActor* Core = HasAuthority() ? Battery.TakeOut(*GetWorld(), InteractionSphere->GetComponentLocation(), 1.f) : nullptr;
	if (Core)
	{
		Changed();
	}
	return Core;
}

void ANeoPlasmaContainer::PutIn(AActor& Thing, const AActor& Carrier)
{
	if (HasAuthority() && Battery.Accepts(Thing))
	{
		Battery.PutIn(Thing);
		Changed();
	}
}

void ANeoPlasmaContainer::HandleHit(AActor* Source, const float Damage, const bool bByBlast)
{
	// The cores are shielded from blasts.
	if (bByBlast || !Battery.HasCores())
	{
		return;
	}
	DamageTaken += Damage;
	if (DamageTaken >= Durability)
	{
		Battery.Spend();
		Changed();
		Battery.Blast.Explode(*this, InteractionSphere->GetComponentLocation(), 1.f, Source);
	}
}

void ANeoPlasmaContainer::Changed()
{
	Show(false);
	ForceNetUpdate();
}

void ANeoPlasmaContainer::OnRep_Battery()
{
	// Before BeginPlay: that shows it.
	if (HasActorBegunPlay())
	{
		Show(!bTold);
	}
	bTold = true;
}

void ANeoPlasmaContainer::Show(const bool bInstant)
{
	if (Battery.HasExploded())
	{
		OnExploded(bInstant);
	}
	else
	{
		OnCoresChanged(Battery.GetCoresLeft(), bInstant);
	}
}

#if WITH_EDITOR
EDataValidationResult ANeoPlasmaContainer::IsDataValid(FDataValidationContext& Context) const
{
	Battery.Validate(Context);
	if (Durability <= 0.f)
	{
		Context.AddError(INVTEXT("The container goes off at a touch: Durability."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
