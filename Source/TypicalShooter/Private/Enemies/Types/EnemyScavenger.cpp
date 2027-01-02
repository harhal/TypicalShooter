#include "Enemies/Types/EnemyScavenger.h"

#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "Recycling/CargoCellsComponent.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/ServiceRobotComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"

AEnemyScavenger::AEnemyScavenger()
{
	Cargo = CreateDefaultSubobject<UCargoComponent>(TEXT("Cargo"));
	Cells = CreateDefaultSubobject<UCargoCellsComponent>(TEXT("Cells"));
	Service = CreateDefaultSubobject<UServiceRobotComponent>(TEXT("Service"));
	Alert = CreateDefaultSubobject<UServiceRobotAlertComponent>(TEXT("Alert"));
	bFightsInGroup = false; // until it attacks
	bCountsInWave = false;
}

void AEnemyScavenger::BeginPlay()
{
	Super::BeginPlay();
	Alert->GetAttackingChangedDelegate().AddWeakLambda(this, [this](const bool bAttacking) { OnAttackingChanged(bAttacking, false); });
	OnAttackingChanged(Alert->IsAttacking(), true);
	if (HasAuthority())
	{
		GetDiedDelegate().AddWeakLambda(this, [this](AEnemyCharacter*) { Service->LeaveStation(); });
	}
}

AActor* AEnemyScavenger::ChooseTarget() const
{
	if (Alert->IsAttacking())
	{
		return Alert->GetFoe();
	}
	if (Service->GetDockPhase() == EDockPhase::None)
	{
		if (AScrapPile* Pile = Cargo->IsFull() ? nullptr : FindNearestPile())
		{
			Service->LeaveStation();
			return Pile;
		}
	}
	return Cargo->IsEmpty() ? nullptr : Service->ChooseStation(*Cargo);
}

AScrapPile* AEnemyScavenger::FindNearestPile() const
{
	const UScrapPileSubsystem* Scrap = GetWorld()->GetSubsystem<UScrapPileSubsystem>();
	AScrapPile* Nearest = nullptr;
	double NearestDistSq = FMath::Square(Service->SearchDistance);
	for (AScrapPile* Pile : Scrap ? Scrap->GetPiles() : TArray<AScrapPile*>())
	{
		const double DistSq = FVector::DistSquared(Pile->GetActorLocation(), GetActorLocation());
		if (DistSq < NearestDistSq && !Skipped.Contains(Pile))
		{
			Nearest = Pile;
			NearestDistSq = DistSq;
		}
	}
	return Nearest;
}

void AEnemyScavenger::SkipTarget(const AActor& Unreachable)
{
	if (Unreachable.IsA<AScrapPile>())
	{
		Skipped.RemoveAll([](const TWeakObjectPtr<const AActor>& Actor) { return !Actor.IsValid(); });
		Skipped.AddUnique(&Unreachable);
	}
}

#if WITH_EDITOR
EDataValidationResult AEnemyScavenger::IsDataValid(FDataValidationContext& Context) const
{
	if (Cargo->Capacity <= 0.f || !Cargo->BayShape.IsValid())
	{
		Context.AddError(INVTEXT("The scavenger needs Cargo -> Capacity and Bay Shape."));
	}
	if (Cells->Cells.IsEmpty() || Cells->Meshes.IsEmpty())
	{
		Context.AddError(INVTEXT("Nobody sees what the scavenger carries: Cells -> Cells and Meshes."));
	}
	if (Service->SearchDistance <= 0.f || Service->WaitDistance <= 0.f)
	{
		Context.AddError(INVTEXT("The scavenger needs Service -> Search Distance and Wait Distance."));
	}
	if (Alert->GrudgeTime <= 0.f || Alert->GrudgeRadius <= 0.f)
	{
		Context.AddError(INVTEXT("The scavenger needs Alert -> Grudge Time and Grudge Radius."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
