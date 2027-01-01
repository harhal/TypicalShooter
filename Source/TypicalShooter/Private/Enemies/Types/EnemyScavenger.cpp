#include "Enemies/Types/EnemyScavenger.h"

#include "Misc/DataValidation.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/ServiceRobotComponent.h"

AEnemyScavenger::AEnemyScavenger()
{
	Cargo = CreateDefaultSubobject<UCargoComponent>(TEXT("Cargo"));
	Service = CreateDefaultSubobject<UServiceRobotComponent>(TEXT("Service"));
}

void AEnemyScavenger::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetDiedDelegate().AddWeakLambda(this, [this](AEnemyCharacter*) { Service->LeaveStation(); });
	}
}

AActor* AEnemyScavenger::ChooseTarget() const
{
	if (!Cargo->IsEmpty())
	{
		return Service->ChooseStation(*Cargo);
	}
	return nullptr;
}

#if WITH_EDITOR
EDataValidationResult AEnemyScavenger::IsDataValid(FDataValidationContext& Context) const
{
	if (Cargo->Capacity <= 0.f || !Cargo->BayShape.IsValid())
	{
		Context.AddError(INVTEXT("The scavenger needs Cargo -> Capacity and Bay Shape."));
	}
	if (Service->SearchDistance <= 0.f || Service->WaitDistance <= 0.f)
	{
		Context.AddError(INVTEXT("The scavenger needs Service -> Search Distance and Wait Distance."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
