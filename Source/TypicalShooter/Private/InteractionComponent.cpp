// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionComponent.h"
#include "Engine/OverlapResult.h"
#include "Algo/Transform.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/InteractionCandidates.h"

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}


void UInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
}


void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                          FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!TraceHandle.IsValid())
	{	
		FCollisionShape TraceSphere = FCollisionShape::MakeSphere(TraceDistance);
		TraceHandle = GetWorld()->AsyncOverlapByChannel(
			GetOwner()->GetActorLocation(), FQuat::Identity, ItemTraceChannel, TraceSphere, 
			FCollisionQueryParams::DefaultQueryParam, FCollisionResponseParams::DefaultResponseParam,
			&OnUpdateOverlapList);
	}
}

void UInteractionComponent::GetOverlapActors(TArray<AActor*>& OutOverlapActors)
{
	OutOverlapActors = OverlapActors;
}

TScriptInterface<IPlayerInteractive> UInteractionComponent::GetInteractionAPI(AActor* Actor)
{	
	if (IsValid(Actor) && Actor->Implements<UPlayerInteractive>())
	{
		return TScriptInterface<IPlayerInteractive>(Actor);
	}
	
	return nullptr;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
void UInteractionComponent::UpdateOverlapList(const FTraceHandle& CompleteTraceHandle, FOverlapDatum& OverlapDatum)
{
	TraceHandle = FTraceHandle();
	
	OverlapActors.Reset(OverlapDatum.OutOverlaps.Num());

	for (const FOverlapResult& Overlap : OverlapDatum.OutOverlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (IsValid(Actor) && Actor != GetOwner())
		{
			OverlapActors.AddUnique(Actor);
		}
	}

	RefreshCandidates();
}

AActor* UInteractionComponent::GetSelectedCandidate() const
{
	const TWeakObjectPtr<AActor>* Selected = Selection.GetSelected();
	return Selected ? Selected->Get() : nullptr;
}

void UInteractionComponent::StepSelection(const int32 Delta)
{
	const int32 PreviousIndex = Selection.GetSelectedIndex();
	Selection.Step(Delta);
	if (Selection.GetSelectedIndex() != PreviousIndex)
	{
		CandidatesChanged.Broadcast();
	}
}

void UInteractionComponent::RefreshCandidates()
{
	TArray<AActor*> Interactive = OverlapActors.FilterByPredicate([](AActor* Actor) { return GetInteractionAPI(Actor) != nullptr; });

	InteractionCandidates::FSortParams Params;
	GetViewPoint(Params.ViewLocation, Params.ViewDirection);
	Params.Range = TraceDistance;
	Params.DistanceWeight = DistanceWeight;
	Params.AngleWeight = AngleWeight;

	TArray<FVector> Locations;
	Algo::Transform(Interactive, Locations, [](const AActor* Actor) { return Actor->GetActorLocation(); });

	TArray<TWeakObjectPtr<AActor>> Sorted;
	for (const int32 Index : InteractionCandidates::SortOrder(Params, Locations))
	{
		Sorted.Add(Interactive[Index]);
	}

	const TArray<TWeakObjectPtr<AActor>> PreviousCandidates = Selection.GetCandidates();
	const int32 PreviousIndex = Selection.GetSelectedIndex();
	Selection.SetCandidates(Sorted);
	if (PreviousCandidates != Sorted || PreviousIndex != Selection.GetSelectedIndex())
	{
		CandidatesChanged.Broadcast();
	}
}

void UInteractionComponent::GetViewPoint(FVector& OutLocation, FVector& OutDirection) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (Controller && Controller->PlayerCameraManager)
	{
		OutLocation = Controller->PlayerCameraManager->GetCameraLocation();
		OutDirection = Controller->PlayerCameraManager->GetCameraRotation().Vector();
		return;
	}

	FRotator Rotation;
	GetOwner()->GetActorEyesViewPoint(OutLocation, Rotation);
	OutDirection = Rotation.Vector();
}

FText UInteractionComponent::GetActionLabel(const EInteractionType Type)
{
	switch (Type)
	{
	case EInteractionType::Open: return NSLOCTEXT("Interaction", "ActionOpen", "OPEN");
	case EInteractionType::Trade: return NSLOCTEXT("Interaction", "ActionTrade", "TRADE");
	case EInteractionType::Press: return NSLOCTEXT("Interaction", "ActionPress", "PRESS");
	case EInteractionType::Insert: return NSLOCTEXT("Interaction", "ActionInsert", "POWER");
	case EInteractionType::Enter: return NSLOCTEXT("Interaction", "ActionEnter", "ENTER");
	case EInteractionType::Customize: return NSLOCTEXT("Interaction", "ActionCustomize", "CUSTOMIZE");
	case EInteractionType::Talk: return NSLOCTEXT("Interaction", "ActionTalk", "TALK");
	case EInteractionType::Read: return NSLOCTEXT("Interaction", "ActionRead", "READ");
	case EInteractionType::Review: return NSLOCTEXT("Interaction", "ActionReview", "REVIEW");
	default: return FText::GetEmpty();
	}
}

FText UInteractionComponent::GetCandidateLabel(AActor* Actor)
{
	const FText Name = GetCandidateName(Actor);
	if (Name.IsEmpty())
	{
		return Name;
	}
	const FText Action = GetActionLabel(IPlayerInteractive::Execute_GetInteractionType(Actor));
	return Action.IsEmpty() ? Name : FText::Format(NSLOCTEXT("Interaction", "RowLabel", "{0} · {1}"), Action, Name);
}

FText UInteractionComponent::GetCandidateName(AActor* Actor)
{
	if (!GetInteractionAPI(Actor))
	{
		return FText::GetEmpty();
	}
	const FText Name = IPlayerInteractive::Execute_GetInteractionName(Actor);
	return Name.IsEmpty() ? FText::FromString(Actor->GetActorNameOrLabel()) : Name;
}
