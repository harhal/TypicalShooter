#include "Recycling/CargoCellsComponent.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Recycling/CargoComponent.h"

UCargoCellsComponent::UCargoCellsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCargoCellsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UCargoComponent* Cargo = GetOwner()->FindComponentByClass<UCargoComponent>())
	{
		Cargo->GetChangedDelegate().AddUObject(this, &UCargoCellsComponent::Show);
		Show();
	}
}

void UCargoCellsComponent::Show() const
{
	const UCargoComponent* Cargo = GetOwner()->FindComponentByClass<UCargoComponent>();
	for (UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(GetOwner()))
	{
		const int32 Cell = Cells.IndexOfByKey(Part->GetFName());
		if (Cell != INDEX_NONE)
		{
			const TObjectPtr<UStaticMesh>* Mesh = Meshes.Find(Recycling::GetKindInCell(Cargo->GetHeld(), Cell));
			Part->SetStaticMesh(Mesh ? Mesh->Get() : nullptr);
		}
	}
}
