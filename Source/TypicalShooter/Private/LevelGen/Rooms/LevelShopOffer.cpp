#include "LevelGen/Rooms/LevelShopOffer.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryStacks.h"
#include "ItemFragment.h"
#include "Components/SphereComponent.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelShopOffer::ALevelShopOffer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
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
	GoodsName = Info ? Info->DisplayName : UnnamedGoods;
}

FText ALevelShopOffer::GetInteractionName_Implementation() const
{
	if (IsSold())
	{
		return FText::Format(SoldNameFormat, DisplayName, GoodsName);
	}
	return FText::Format(OfferNameFormat, DisplayName, GoodsName,
		JunkPrice::Describe(Price));
}

FItemsContainerCaption ALevelShopOffer::GetCaption() const
{
	FItemsContainerCaption Caption;
	Caption.Title = GoodsName;
	if (IsSold())
	{
		Caption.Detail = SoldDetail;
		Caption.Hint = SoldHint;
		return Caption;
	}
	Caption.Detail = FText::Format(PriceDetailFormat, JunkPrice::DescribeProgress(Price, GetItems()));
	Caption.Hint = PriceHint;
	return Caption;
}

void ALevelShopOffer::BeginPlay()
{
	Super::BeginPlay();
	UpdateLamps();
	OnTileStateChanged(GetTileState(), true);
	if (IsSold())
	{
		OnSold(true);
	}
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*) { OnStateChanged(); });
	// A stack that grew pays too.
	InventoryComponent->GetItemStateChangedDelegate().AddWeakLambda(this, [this](UInventoryComponent*, UInventoryItem*)
	{
		CaptionChanged.Broadcast();
		if (HasAuthority())
		{
			TrySell();
		}
	});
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
	const TArray<UInventoryItem*> Payment = JunkPrice::PickPayment(Price, GetItems());
	if (Payment.IsEmpty())
	{
		return;
	}
	// Set first: the changes below fire layout events that come back here.
	States->SetNeedsPower(false);
	UInventoryComponent::FScopedLayoutBatch Batch(InventoryComponent);
	for (UInventoryItem* Item : Payment)
	{
		InventoryStacks::RemoveUnit(*InventoryComponent, *Item);
	}
	if (const TOptional<FHhAxialCoord> Free = InventoryComponent->FindFreeLocation())
	{
		InventoryComponent->AddItem(Goods, *Free);
	}
}

TArray<UInventoryItem*> ALevelShopOffer::GetItems() const
{
	TArray<UInventoryItem*> Items;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : InventoryComponent->GetPlacedItems())
	{
		Items.Add(Placed.Key);
	}
	return Items;
}

ETileState ALevelShopOffer::GetTileState() const
{
	return States->GetState();
}

void ALevelShopOffer::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLamps();
}

void ALevelShopOffer::OnStateChanged()
{
	UpdateLamps();
	OnTileStateChanged(GetTileState(), false);
	if (IsSold())
	{
		OnSold(false);
	}
	CaptionChanged.Broadcast();
}

void ALevelShopOffer::UpdateLamps()
{
	LevelObjectLamps::ShowState(*this, StateIndicatorMapping::ForState(States->GetState()));
}

void ALevelShopOffer::OnSold_Implementation(bool bInstant)
{
}

void ALevelShopOffer::OnTileStateChanged_Implementation(ETileState NewState, bool bInstant)
{
}

#if WITH_EDITOR
EDataValidationResult ALevelShopOffer::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	for (const FText* Text : {&DisplayName, &OfferNameFormat, &SoldNameFormat, &PriceDetailFormat, &PriceHint, &SoldDetail, &SoldHint, &UnnamedGoods})
	{
		if (Text->IsEmpty())
		{
			Context.AddError(INVTEXT("A shop offer needs all its texts (DisplayName and those of the Shop category)."));
			return EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif
