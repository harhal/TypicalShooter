#include "Materialization/MaterializationComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materialization/MaterializationSettings.h"
#include "Net/UnrealNetwork.h"
#include "ServerClock.h"
#include "TimerManager.h"

UMaterializationComponent::UMaterializationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMaterializationComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMaterializationComponent, Start);
}

void UMaterializationComponent::BeginPlay()
{
	Super::BeginPlay();
	Follow();
}

bool UMaterializationComponent::Appear()
{
	return Begin(EMaterializationPass::Appear);
}

bool UMaterializationComponent::Vanish()
{
	return CanVanish() && Begin(EMaterializationPass::Vanish);
}

bool UMaterializationComponent::Begin(const EMaterializationPass Pass)
{
	if (!GetOwner()->HasAuthority() || Going != EMaterializationPass::None || GetDefault<UMaterializationSettings>()->GetBodyTime() <= 0.f)
	{
		return false;
	}
	Start.Pass = Pass;
	Start.Time = ServerClock::Now(GetWorld());
	Going = Pass;
	// Before BeginPlay: that does it.
	if (HasBegunPlay())
	{
		Follow();
	}
	GetOwner()->ForceNetUpdate();
	return true;
}

void UMaterializationComponent::OnRep_Start()
{
	// Before BeginPlay: that does it.
	if (HasBegunPlay())
	{
		Follow();
	}
}

void UMaterializationComponent::Follow()
{
	const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
	const float Elapsed = FMath::Max(0.0, ServerClock::Now(GetWorld()) - Start.Time);
	const bool bRises = Elapsed < Times.GetBodyTime();
	// Nothing comes back after a vanish: it stays in its pass until the actor goes.
	Going = bRises || Start.Pass == EMaterializationPass::Vanish ? Start.Pass : EMaterializationPass::None;
	if (Start.Pass == EMaterializationPass::None || Elapsed >= Times.GetPassTime())
	{
		return;
	}
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (bRises)
	{
		Timers.SetTimer(DoneTimer, this, &UMaterializationComponent::Finish, Times.GetBodyTime() - Elapsed);
	}
	if (Start.Pass == EMaterializationPass::Vanish && GetOwner()->HasAuthority())
	{
		Timers.SetTimer(RemoveTimer, this, &UMaterializationComponent::RemoveOwner, Times.GetPassTime() - Elapsed);
	}
	HandleStarted(Start.Pass);
	OnStarted.Broadcast(Start.Pass, Elapsed);
}

void UMaterializationComponent::Finish()
{
	Going = Start.Pass == EMaterializationPass::Vanish ? Start.Pass : EMaterializationPass::None;
	HandleDone(Start.Pass);
	OnDone.Broadcast(Start.Pass);
}

void UMaterializationComponent::RemoveOwner()
{
	GetOwner()->Destroy();
}
