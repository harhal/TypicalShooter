#include "Shop/LevelShopOffer.h"

#include "InventoryComponent.h"
#include "ItemFragment.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "UObject/ConstructorHelpers.h"

ALevelShopOffer::ALevelShopOffer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetStaticMesh(Cube.Object);
	// A counter.
	Body->SetRelativeScale3D(FVector(0.6f, 0.9f, 0.9f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
	if (!RootComponent)
	{
		RootComponent = SphereCollision;
	}
	Body->SetupAttachment(RootComponent);
	// Over the counter (top at 90 cm).
	Lamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(RootComponent);
	Lamps->SetRelativeLocation(FVector(0.f, 0.f, 115.f));
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
	InventoryComponent->SetGridRadius(1);
	DisplayName = NSLOCTEXT("TypicalShooter", "LevelShopOfferName", "Shop");
	OfferMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_DefaultColorway.MI_DefaultColorway")));
	SoldMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
}

void ALevelShopOffer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelShopOffer, Price);
	DOREPLIFETIME(ALevelShopOffer, GoodsName);
}

void ALevelShopOffer::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (HasAuthority())
	{
		// The payment is its source of power.
		States->SetNeedsPower(true);
	}
}

bool ALevelShopOffer::IsSold() const
{
	return States->CanUse();
}

void ALevelShopOffer::SetOffer(const FInventoryItemManifest& InGoods, const TArray<FJunkAmount>& InPrice)
{
	Goods = InGoods;
	Price = InPrice;
	const FInfo_ItemFragment* Info = Goods.GetFragmentOfType<FInfo_ItemFragment>();
	GoodsName = Info ? Info->DisplayName : NSLOCTEXT("TypicalShooter", "LevelShopOfferGoods", "Goods");
}

FText ALevelShopOffer::GetInteractionName_Implementation() const
{
	if (IsSold())
	{
		return FText::Format(NSLOCTEXT("TypicalShooter", "LevelShopOfferSold", "{0} · {1} · sold"), DisplayName, GoodsName);
	}
	return FText::Format(NSLOCTEXT("TypicalShooter", "LevelShopOfferFor", "{0} · {1} for {2}"), DisplayName, GoodsName,
		JunkPrice::Describe(Price));
}

FItemsContainerCaption ALevelShopOffer::GetCaption() const
{
	FItemsContainerCaption Caption;
	Caption.Title = GoodsName;
	if (IsSold())
	{
		Caption.Detail = NSLOCTEXT("TypicalShooter", "LevelShopOfferCaptionSold", "Sold");
		Caption.Hint = NSLOCTEXT("TypicalShooter", "LevelShopOfferHintSold", "Take the goods.");
		return Caption;
	}
	TArray<UInventoryItem*> Items;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : InventoryComponent->GetPlacedItems())
	{
		Items.Add(Placed.Key);
	}
	Caption.Detail = FText::Format(NSLOCTEXT("TypicalShooter", "LevelShopOfferCaptionPrice", "Price: {0}"), JunkPrice::DescribeProgress(Price, Items));
	Caption.Hint = NSLOCTEXT("TypicalShooter", "LevelShopOfferHint", "Put the junk of the price here: it turns into the goods.");
	return Caption;
}

void ALevelShopOffer::BeginPlay()
{
	Super::BeginPlay();
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*)
	{
		UpdateBody();
		CaptionChanged.Broadcast();
	});
	UpdateBody();
	if (HasAuthority())
	{
		InventoryComponent->GetLayoutChangedDelegate().AddWeakLambda(this, [this](UInventoryComponent*, const FInventoryLayoutChange&) { TrySell(); });
	}
}

void ALevelShopOffer::TrySell()
{
	if (IsSold())
	{
		return;
	}
	TArray<UInventoryItem*> Items;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : InventoryComponent->GetPlacedItems())
	{
		Items.Add(Placed.Key);
	}
	const TArray<UInventoryItem*> Payment = JunkPrice::PickPayment(Price, Items);
	if (Payment.IsEmpty())
	{
		return;
	}
	// Set first: the changes below fire layout events that come back here.
	States->SetNeedsPower(false);
	UInventoryComponent::FScopedLayoutBatch Batch(InventoryComponent);
	for (const UInventoryItem* Item : Payment)
	{
		InventoryComponent->RemoveItem(Item);
	}
	if (const TOptional<FHhAxialCoord> Free = InventoryComponent->FindFreeLocation())
	{
		InventoryComponent->AddItem(Goods, *Free);
	}
}

void ALevelShopOffer::UpdateBody()
{
	Body->SetMaterial(0, (IsSold() ? SoldMaterial : OfferMaterial).LoadSynchronous());
	Lamps->SetState(StateIndicatorMapping::ForState(States->GetState()));
}
