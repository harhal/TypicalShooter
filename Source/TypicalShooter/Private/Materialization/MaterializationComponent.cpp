#include "Materialization/MaterializationComponent.h"

#include "Components/PrimitiveComponent.h"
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

float UMaterializationComponent::GetElapsed() const
{
	return FMath::Max(0.0, ServerClock::Now(GetWorld()) - Start.Time);
}

FMaterializationProgress UMaterializationComponent::GetProgress() const
{
	const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
	FMaterializationProgress Progress;
	Progress.Elapsed = Start.Pass == EMaterializationPass::None ? Times.GetPassTime() : GetElapsed();
	const auto Share = [&Progress](const float From, const float Length)
	{
		return Length > 0.f ? FMath::Clamp((Progress.Elapsed - From) / Length, 0.f, 1.f) : 1.f;
	};
	Progress.Draw = Share(0.f, Times.DrawTime);
	Progress.Rise = Share(Times.DrawTime, Times.RiseTime);
	Progress.Fade = Share(Times.GetBodyTime(), Times.FadeTime);
	return Progress;
}

void UMaterializationComponent::GetBodySize(FVector& Floor, float& Radius, float& Height) const
{
	const AActor& Body = *GetOwner();
	float HalfHeight = 0.f;
	FVector Centre = Body.GetActorLocation();
	const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Body.GetRootComponent());
	if (Root && Root->IsCollisionEnabled())
	{
		Body.GetSimpleCollisionCylinder(Radius, HalfHeight);
	}
	else
	{
		// The origin says nothing about the middle of it: what collides of it, or else what is seen of it.
		FVector Extent;
		Body.GetActorBounds(true, Centre, Extent);
		if (Extent.IsNearlyZero())
		{
			Body.GetActorBounds(false, Centre, Extent);
		}
		Radius = Extent.Size2D();
		HalfHeight = Extent.Z;
	}
	Floor = Centre - HalfHeight * FVector::UpVector;
	Height = 2.f * HalfHeight;
}

void UMaterializationComponent::MulticastHitBlocked_Implementation(const FVector_NetQuantize Location, const FVector_NetQuantizeNormal Direction)
{
	OnHitBlocked.Broadcast(Location, Direction);
}

void UMaterializationComponent::Follow()
{
	const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
	const float Elapsed = GetElapsed();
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
	ShowCircle();
	HandleStarted(Start.Pass);
	OnStarted.Broadcast(Start.Pass, Elapsed);
}

void UMaterializationComponent::ShowCircle()
{
	if (Circle.IsValid())
	{
		Circle->Destroy();
	}
	UClass* Class = GetNetMode() == NM_DedicatedServer ? nullptr : GetDefault<UMaterializationSettings>()->CircleClass.LoadSynchronous();
	if (Class)
	{
		FActorSpawnParameters Params;
		Params.Owner = GetOwner();
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Circle = GetWorld()->SpawnActor<AActor>(Class, GetOwner()->GetActorLocation(), FRotator::ZeroRotator, Params);
	}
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
