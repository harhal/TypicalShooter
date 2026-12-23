#include "LevelGen/Rooms/LevelMechanism.h"

#include "InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"
#include "Misc/DataValidation.h"
#include "PowerGrid/PowerSourceResource.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelMechanism::ALevelMechanism(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	if (!RootComponent)
	{
		RootComponent = SphereCollision;
	}
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
}

void ALevelMechanism::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLamps();
}

void ALevelMechanism::BeginPlay()
{
	Super::BeginPlay();
	LevelObjectLamps::FollowSources(*this, *States);
	UpdateLock();
	UpdateLamps();
	if (HasAuthority())
	{
		InventoryComponent->GetLayoutChangedDelegate().AddWeakLambda(this, [this](UInventoryComponent*, const FInventoryLayoutChange&) { Refresh(); });
		Refresh();
	}
	OnTileStateChanged(GetTileState(), true);
	OnPoweringChanged(IsPowering(), true);
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { OnStateChanged(); });
	States->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { OnPoweringChanged(IsPowering(), false); });
}

void ALevelMechanism::OnStateChanged()
{
	UpdateLock();
	UpdateLamps();
	OnTileStateChanged(GetTileState(), false);
}

void ALevelMechanism::InsertElement()
{
	const FInventoryItemManifest Element = Resource == EPowerSourceRefill::Battery ? GameItems::MakeBattery() : GameItems::MakeSoul();
	for (int32 Index = 0; Index < ResourceCount; ++Index)
	{
		const TOptional<FHhAxialCoord> Location = InventoryComponent->FindFreeLocation();
		if (Location)
		{
			InventoryComponent->AddItem(Element, *Location);
		}
	}
	Refresh();
}

void ALevelMechanism::Refresh()
{
	States->SetPowering(PowerSourceResource::FindItems(*InventoryComponent, Resource, ResourceCount).Num() >= ResourceCount);
}

bool ALevelMechanism::IsPowering() const
{
	return States->IsPowering();
}

ETileState ALevelMechanism::GetTileState() const
{
	return States->GetState();
}

FText ALevelMechanism::GetInteractionName_Implementation() const
{
	if (!States->CanUse())
	{
		return States->AddStateTo(DisplayName);
	}
	return FText::Format(IsPowering() ? PoweringNameFormat : NeedsNameFormat, DisplayName);
}

void ALevelMechanism::UpdateLock()
{
	InventoryComponent->SetLocked(!States->CanUse());
}

void ALevelMechanism::UpdateLamps()
{
	LevelObjectLamps::ShowState(*this, StateIndicatorMapping::ForState(States->GetState()));
}

void ALevelMechanism::OnPoweringChanged_Implementation(bool bNowPowering, bool bInstant)
{
}

void ALevelMechanism::OnTileStateChanged_Implementation(ETileState NewState, bool bInstant)
{
}

#if WITH_EDITOR
EDataValidationResult ALevelMechanism::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (DisplayName.IsEmpty() || NeedsNameFormat.IsEmpty() || PoweringNameFormat.IsEmpty())
	{
		Context.AddError(INVTEXT("A mechanism needs its names in the interaction list (DisplayName, NeedsNameFormat, PoweringNameFormat)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
