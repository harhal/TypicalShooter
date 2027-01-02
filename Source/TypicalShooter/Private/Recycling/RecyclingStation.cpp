#include "Recycling/RecyclingStation.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "InventoryComponent.h"
#include "InventoryStacks.h"
#include "Items/ItemDefinition.h"
#include "ItemsContainer.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingStationType.h"
#include "ServerClock.h"
#include "SmartObjectComponent.h"
#include "TimerManager.h"

ARecyclingStation::ARecyclingStation()
{
	bReplicates = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Bay = CreateDefaultSubobject<USceneComponent>(TEXT("Bay"));
	Bay->SetupAttachment(GetRootComponent());
	Place = CreateDefaultSubobject<USmartObjectComponent>(TEXT("Place"));
	Place->SetupAttachment(Bay);
	TrayPlace = CreateDefaultSubobject<USceneComponent>(TEXT("Tray Place"));
	TrayPlace->SetupAttachment(GetRootComponent());
}

void ARecyclingStation::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		State.RunsLeft = Type ? Type->RunsUntilLocked : 0;
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Tray = TrayClass ? GetWorld()->SpawnActor<AItemsContainer>(TrayClass, TrayPlace->GetComponentTransform(), Params) : nullptr;
		if (Tray)
		{
			Tray->GetItemRemovedDelegate().AddWeakLambda(this, [this](const UInventoryItem*) { FillTray(); });
		}
	}
	ShowAll();
}

void ARecyclingStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Tray && HasAuthority())
	{
		Tray->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

FTransform ARecyclingStation::GetBayPlace() const
{
	return Bay->GetComponentTransform();
}

FVector ARecyclingStation::GetApproach() const
{
	return Bay->GetComponentLocation() + ApproachDistance * Bay->GetForwardVector();
}

void ARecyclingStation::GetMoveGoalReachTest(const AActor* MovingActor, const FVector& MoveOffset, FVector& GoalOffset, float& GoalRadius, float& GoalHalfHeight) const
{
	GoalOffset = FVector::ZeroVector;
	GoalRadius = 0.f;
	GoalHalfHeight = MovingActor ? MovingActor->GetSimpleCollisionHalfHeight() : 0.f;
}

bool ARecyclingStation::Accepts(const UCargoComponent& InCargo) const
{
	return Type && InCargo.BayShape.IsValid() && InCargo.BayShape == Type->BayShape && Recycling::CanProcess(InCargo.GetHeld(), Type->Outputs);
}

bool ARecyclingStation::Absorb(AActor& Robot)
{
	UCargoComponent* Brought = Robot.FindComponentByClass<UCargoComponent>();
	if (!HasAuthority() || !IsFree() || !Brought || !Accepts(*Brought))
	{
		return false;
	}
	for (const FCargoUnits& Units : Brought->TakeAll())
	{
		Recycling::Merge(Cargo, Units.Kind, Units.Amount);
	}
	Inside = &Robot;
	const FRecyclingStationState Before = State;
	State.bProcessing = true;
	State.StartedAt = ServerClock::Now(GetWorld());
	Changed(Before);
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ARecyclingStation::Finish, Type->ProcessingTime);
	return true;
}

void ARecyclingStation::Finish()
{
	if (Inside)
	{
		Inside->Destroy();
		Inside = nullptr;
	}
	for (const Recycling::FMade& Made : Recycling::Process(Cargo, Type->Outputs))
	{
		for (int32 Index = 0; Index < Made.Count; ++Index)
		{
			Waiting.Add(Made.Item);
		}
	}
	const FRecyclingStationState Before = State;
	State.bProcessing = false;
	State.RunsLeft = FMath::Max(0, State.RunsLeft - 1);
	Changed(Before);
	FillTray();
}

void ARecyclingStation::FillTray()
{
	// Stacking may report removals of its own.
	if (!Tray || bFillingTray)
	{
		return;
	}
	const TGuardValue<bool> Guard(bFillingTray, true);
	Waiting.RemoveAll([this](const TObjectPtr<const UItemDefinition>& Item)
	{
		return InventoryStacks::Add(*Tray->InventoryComponent, Item->Manifest) != nullptr;
	});
}

void ARecyclingStation::Changed(const FRecyclingStationState& Before)
{
	ShowChange(Before);
	ForceNetUpdate();
}

void ARecyclingStation::OnRep_State(const FRecyclingStationState& Before)
{
	// Before BeginPlay: that shows it. What came first was found so, the rest happens before one's eyes.
	if (!HasActorBegunPlay())
	{
		return;
	}
	if (bTold)
	{
		ShowChange(Before);
	}
	else
	{
		ShowAll();
	}
	bTold = true;
}

void ARecyclingStation::ShowAll()
{
	if (State.bProcessing)
	{
		OnProcessingStarted(static_cast<float>(FMath::Max(0.0, ServerClock::Now(GetWorld()) - State.StartedAt)), true);
	}
	else
	{
		OnProcessingFinished(true);
	}
	OnRunsLeftChanged(State.RunsLeft, true);
}

void ARecyclingStation::ShowChange(const FRecyclingStationState& Before)
{
	if (State.bProcessing && !Before.bProcessing)
	{
		OnProcessingStarted(0.f, false);
	}
	else if (!State.bProcessing && Before.bProcessing)
	{
		OnProcessingFinished(false);
	}
	if (State.RunsLeft != Before.RunsLeft)
	{
		OnRunsLeftChanged(State.RunsLeft, false);
	}
}

void ARecyclingStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARecyclingStation, State);
}

#if WITH_EDITOR
EDataValidationResult ARecyclingStation::IsDataValid(FDataValidationContext& Context) const
{
	if (!Type || !TrayClass || ApproachDistance <= 0.f)
	{
		Context.AddError(INVTEXT("The station needs its Type, a Tray Class and Approach Distance."));
	}
	if (!Place->GetBaseDefinition())
	{
		Context.AddError(INVTEXT("No robot finds the station: Place -> Definition."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
