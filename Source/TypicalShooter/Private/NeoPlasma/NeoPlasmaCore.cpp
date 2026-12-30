#include "NeoPlasma/NeoPlasmaCore.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaTriggerComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

ANeoPlasmaCore::ANeoPlasmaCore()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	Ball = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball"));
	SetRootComponent(Ball);
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(Ball);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
	Trigger = CreateDefaultSubobject<UNeoPlasmaTriggerComponent>(TEXT("Trigger"));
}

ANeoPlasmaCore* ANeoPlasmaCore::Drop(UWorld& World, const TSubclassOf<ANeoPlasmaCore> Class, const FTransform& Place, const FVector& Velocity,
	const float DamageScale)
{
	ANeoPlasmaCore* Core = Class ? World.SpawnActorDeferred<ANeoPlasmaCore>(Class, Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn) : nullptr;
	if (Core)
	{
		Core->Scale = DamageScale;
		Core->FinishSpawning(Place);
		Core->Ball->SetPhysicsLinearVelocity(Velocity);
	}
	return Core;
}

void ANeoPlasmaCore::BeginPlay()
{
	Super::BeginPlay();
	Trigger->GetTriggered().BindUObject(this, &ANeoPlasmaCore::HandleHit);
}

void ANeoPlasmaCore::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ANeoPlasmaCore, bCarried);
}

void ANeoPlasmaCore::SetCarried(const bool bInCarried)
{
	bCarried = bInCarried;
	GetWorldTimerManager().ClearTimer(ChainTimer);
	ApplyCarried();
	ForceNetUpdate();
}

void ANeoPlasmaCore::ApplyCarried()
{
	Ball->SetSimulatePhysics(!bCarried);
	Ball->SetCollisionEnabled(bCarried ? ECollisionEnabled::NoCollision : GetDefault<ANeoPlasmaCore>(GetClass())->Ball->GetCollisionEnabled());
	InteractionSphere->SetCollisionEnabled(bCarried ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	if (bCarried && !HasAuthority())
	{
		OnRep_AttachmentReplication(); // may have come while it still rolled
	}
}

void ANeoPlasmaCore::HandleHit(AActor* Source, const float Damage, const bool bByBlast)
{
	if (bCarried)
	{
		return;
	}
	if (!bByBlast || ChainDelay <= 0.f)
	{
		Explode(Source);
	}
	else if (!ChainTimer.IsValid())
	{
		const TWeakObjectPtr<AActor> Credited = Source;
		GetWorldTimerManager().SetTimer(ChainTimer, FTimerDelegate::CreateWeakLambda(this, [this, Credited]() { Explode(Credited.Get()); }), ChainDelay, false);
	}
}

void ANeoPlasmaCore::Explode(AActor* Source)
{
	if (bExploded || !HasAuthority())
	{
		return;
	}
	bExploded = true;
	Blast.Explode(*this, GetActorLocation(), Scale, Source);
	MulticastExploded();
	Destroy();
}

void ANeoPlasmaCore::MulticastExploded_Implementation()
{
	OnExploded();
}

#if WITH_EDITOR
EDataValidationResult ANeoPlasmaCore::IsDataValid(FDataValidationContext& Context) const
{
	if (!Blast.IsComplete())
	{
		Context.AddError(INVTEXT("The core goes off without a blast or a pool: Blast."));
	}
	if (!Ball->GetStaticMesh() || !Ball->BodyInstance.bSimulatePhysics)
	{
		Context.AddError(INVTEXT("The core does not roll: Ball -> Static Mesh, Simulate Physics."));
	}
	if (DisplayName.IsEmpty())
	{
		Context.AddError(INVTEXT("The core has no name in the interaction list: Display Name."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
