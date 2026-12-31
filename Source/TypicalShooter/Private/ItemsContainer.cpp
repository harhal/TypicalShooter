// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemsContainer.h"

#include "HhGridFunctions.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryStacks.h"
#include "Loot/LootAreas.h"
#include "Loot/LootRarity.h"
#include "Loot/LootTable.h"
#include "Net/UnrealNetwork.h"
#include "PersonalContents.h"
#include "TypicalShooter.h"
#include "UI/ItemInfo/ItemInfoSettings.h"


AItemsContainer::AItemsContainer(const FObjectInitializer& ObjectInitializer) : 
	Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	
	SphereCollision = ObjectInitializer.CreateDefaultSubobject<USphereComponent>(this, TEXT("SphereCollision"));
	SetRootComponent(SphereCollision);
	SphereCollision->SetCollisionObjectType(ECC_GameTraceChannel2);
	SphereCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereCollision->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
	
	InventoryComponent = ObjectInitializer.CreateDefaultSubobject<UInventoryComponent>(this, TEXT("InventoryComponent"));
}

void AItemsContainer::BeginPlay()
{
	Super::BeginPlay();
	
	if (!HasAuthority())
	{
		return;
	}
	RolledSeed = LootSeed != 0 ? LootSeed : FMath::Rand();
	if (!HasPersonalContents())
	{
		PlaceManifestItems(*InventoryComponent);
	}
}

void AItemsContainer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		for (APersonalContents* Contents : PersonalContents)
		{
			if (IsValid(Contents))
			{
				Contents->Destroy();
			}
		}
	}
	PersonalContents.Reset();
	Super::EndPlay(EndPlayReason);
}

UInventoryComponent* AItemsContainer::OpenFor(APlayerController& Player)
{
	if (UInventoryComponent* Opened = GetInventoryFor(&Player))
	{
		return Opened;
	}
	APersonalContents* Contents = APersonalContents::Spawn(*this, Player);
	AddPersonalContents(*Contents);
	UInventoryComponent& Inventory = *Contents->GetInventory();
	PlaceManifestItems(Inventory);

	const APawn* Pawn = Player.GetPawn();
	const UInventoryComponent* Carried = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
	const int32 Seed = static_cast<int32>(HashCombine(GetTypeHash(RolledSeed), GetTypeHash(LootAreas::GetPlayerNumber(Player))));
	PlaceLootItems(Inventory, Seed, Carried ? Carried->GetClosedRoles() : LootAreas::GetClosedRoles(*GetWorld()));
	return &Inventory;
}

UInventoryComponent* AItemsContainer::GetInventoryFor(const APlayerController* Player) const
{
	if (!HasPersonalContents())
	{
		return InventoryComponent;
	}
	const TObjectPtr<APersonalContents>* Own = PersonalContents.FindByPredicate([Player](const APersonalContents* Contents)
	{
		return IsValid(Contents) && Player && Contents->GetOwner() == Player;
	});
	return Own ? (*Own)->GetInventory() : nullptr;
}

void AItemsContainer::AddPersonalContents(APersonalContents& Contents)
{
	PersonalContents.AddUnique(&Contents);
}

void AItemsContainer::PlaceLootItems(UInventoryComponent& Inventory, const int32 Seed, const FGameplayTagContainer& ClosedRoles) const
{
	const TArray<FInventoryItemManifest> Loot = LootTable->Roll(LootLevel, Seed, LootRarity, ClosedRoles);
	int32 Placed = 0;
	for (const FInventoryItemManifest& Manifest : Loot)
	{
		Placed += InventoryStacks::Add(Inventory, Manifest) ? 1 : 0;
	}
	if (Placed < Loot.Num())
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: %d of %d loot items did not fit"), *GetName(), Loot.Num() - Placed, Loot.Num());
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: placed %d loot items from %s (level %d, seed %d)"),
		*GetName(), Placed, *GetNameSafe(LootTable), LootLevel, Seed);
}

void AItemsContainer::PlaceManifestItems(UInventoryComponent& Inventory) const
{
	int32 ItemIdx = 0;
	for (const FInstancedStruct& ItemManifest : ItemsManifest)
	{
		// Entries left empty in the editor have no struct set.
		const FInventoryItemManifest* Manifest = ItemManifest.GetPtr<FInventoryItemManifest>();
		if (!Manifest)
		{
			continue;
		}

		const FHhAxialCoord ItemCoords = UHhGridFunctions::MakeHexAxialCoordFromSpiral(ItemIdx);
		if (Inventory.AddItem(*Manifest, ItemCoords))
		{
			ItemIdx++;
		}
	}

	UE_LOG(LogTypicalShooter, Log, TEXT("%s: placed %d of %d manifest items"),
		*GetName(), Inventory.GetNumItems(), ItemsManifest.Num());
}

void AItemsContainer::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION(ThisClass, LootLevel, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, LootRarity, COND_InitialOnly);
}

TArray<TPair<UInventoryItem*, FHhAxialCoord>> AItemsContainer::GetPlacedItems() const
{
	return InventoryComponent->GetPlacedItems();
}

FItemAddedDelegate& AItemsContainer::GetItemAddedDelegate()
{
	return InventoryComponent->GetItemAddedDelegate();
}

FItemRemovedDelegate& AItemsContainer::GetItemRemovedDelegate()
{
	return InventoryComponent->GetItemRemovedDelegate();
}

FItemMovedDelegate& AItemsContainer::GetItemMovedDelegate()
{
	return InventoryComponent->GetItemMovedDelegate();
}

void AItemsContainer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}


int32 AItemsContainer::GetGridRadius() const
{
	return InventoryComponent->GetGridRadius();
}

int32 AItemsContainer::GetMaxGridRadius() const
{
	return InventoryComponent->GetMaxGridRadius();
}

FSimpleMulticastDelegate* AItemsContainer::GetGridRadiusChangedDelegate()
{
	return InventoryComponent->GetGridRadiusChangedDelegate();
}

void AItemsContainer::RequestTransferItem(UInventoryItem* Item, const TScriptInterface<IItemsContainer_Model>& Target, const FHhAxialCoord& Location)
{
	InventoryComponent->RequestTransferItem(Item, Target, Location);
}

bool AItemsContainer::CanBeAccessedBy(const AActor* Accessor) const
{
	if (!Accessor)
	{
		return false;
	}
	const float Reach = SphereCollision->GetScaledSphereRadius() + AccessRangeTolerance;
	return FVector::DistSquared(Accessor->GetActorLocation(), GetActorLocation()) <= FMath::Square(Reach);
}

FText AItemsContainer::GetInteractionName_Implementation() const
{
	return DisplayName;
}

FInteractionDetail AItemsContainer::GetInteractionDetail_Implementation() const
{
	const ULootRarity* Rarity = LootTable ? LootTable->GetRarity(LootRarity) : nullptr;
	if (!Rarity)
	{
		return FInteractionDetail();
	}
	FInteractionDetail Detail;
	Detail.Text = FText::Format(UItemInfoSettings::Get().RarityFormat, Rarity->DisplayName, FText::AsNumber(LootLevel));
	Detail.Color = Rarity->Color;
	return Detail;
}
