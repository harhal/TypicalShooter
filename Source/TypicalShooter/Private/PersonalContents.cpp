#include "PersonalContents.h"

#include "Engine/World.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "Net/UnrealNetwork.h"
#include "TypicalShooterPlayerController.h"

APersonalContents::APersonalContents()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
}

void APersonalContents::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ThisClass, Container, COND_InitialOnly);
}

APersonalContents* APersonalContents::Spawn(AItemsContainer& InContainer, APlayerController& Player)
{
	APersonalContents* Contents = InContainer.GetWorld()->SpawnActorDeferred<APersonalContents>(StaticClass(), FTransform::Identity, &Player);
	Contents->Container = &InContainer;
	Contents->Inventory->SetGridRadius(InContainer.InventoryComponent->GetGridRadius());
	Contents->FinishSpawning(FTransform::Identity);
	return Contents;
}

void APersonalContents::OnRep_Container()
{
	if (!Container)
	{
		return;
	}
	Container->AddPersonalContents(*this);
	if (ATypicalShooterPlayerController* Player = Cast<ATypicalShooterPlayerController>(GetOwner()))
	{
		Player->HandleContainerContentsArrived(*Container);
	}
}
