#include "Weapons/ActiveWeaponComponent.h"

#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Net/UnrealNetwork.h"

UActiveWeaponComponent::UActiveWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UActiveWeaponComponent::OnRegister()
{
	Super::OnRegister();
	if (!Builds.IsValid())
	{
		SetBuilds(GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr);
	}
}

void UActiveWeaponComponent::OnUnregister()
{
	SetBuilds(nullptr);
	Super::OnUnregister();
}

void UActiveWeaponComponent::SetBuilds(UItemBuildComponent* InBuilds)
{
	if (UItemBuildComponent* Old = Builds.Get())
	{
		Old->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	BuildsChangedHandle.Reset();
	Builds = InBuilds;
	if (InBuilds)
	{
		BuildsChangedHandle = InBuilds->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
		HandleBuildsChanged(InBuilds);
	}
}

TArray<int32> UActiveWeaponComponent::GetWeaponSlots() const
{
	const UInventoryComponent* Inventory = Builds.IsValid() ? Builds->GetInventory() : nullptr;
	const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr;
	TArray<int32> Found;
	for (int32 Slot = 0; Layout && Slot < Layout->Slots.Num(); ++Slot)
	{
		if (Layout->Slots[Slot].Role == ItemBuildTags::Item_Role_Weapon)
		{
			Found.Add(Slot);
		}
	}
	// Half a cell to the right per row down.
	const auto GetX = [Layout](const int32 Slot)
	{
		const FIntVector2& Cell = Layout->Slots[Slot].Location.CellCoord;
		return Cell.X + Cell.X + Cell.Y;
	};
	Found.StableSort([&GetX](const int32 A, const int32 B) { return GetX(A) < GetX(B); });
	return Found;
}

bool UActiveWeaponComponent::SelectAt(const int32 Position)
{
	const TArray<int32> Slots = GetWeaponSlots();
	return Slots.IsValidIndex(Position) && Select(Slots[Position]);
}

bool UActiveWeaponComponent::Step(const int32 Direction)
{
	const TArray<int32> Slots = GetWeaponSlots().FilterByPredicate([this](const int32 Slot) { return HasWeapon(Slot); });
	const int32 Current = Slots.Find(ActiveSlot);
	if (Direction == 0 || Current == INDEX_NONE || Slots.Num() <= 1)
	{
		return false;
	}
	return Select(Slots[(Current + FMath::Sign(Direction) + Slots.Num()) % Slots.Num()]);
}

bool UActiveWeaponComponent::HasWeapon(const int32 Slot) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	return Build && Build->GetBase();
}

bool UActiveWeaponComponent::Select(const int32 Slot)
{
	if (!HasWeapon(Slot) || !GetWeaponSlots().Contains(Slot))
	{
		return false;
	}
	if (GetOwner()->HasAuthority())
	{
		SetActiveSlot(Slot);
	}
	else
	{
		ServerSelect(Slot);
	}
	return true;
}

void UActiveWeaponComponent::ServerSelect_Implementation(const int32 Slot)
{
	Select(Slot);
}

void UActiveWeaponComponent::SetActiveSlot(const int32 Slot)
{
	if (ActiveSlot != Slot)
	{
		ActiveSlot = Slot;
		ChangedDelegate.Broadcast();
	}
}

void UActiveWeaponComponent::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || HasWeapon(ActiveSlot))
	{
		return;
	}
	// In the layout's order, where the slot with the built-in weapon comes first.
	TArray<int32> Slots = GetWeaponSlots();
	Slots.Sort();
	const int32* First = Slots.FindByPredicate([this](const int32 Slot) { return HasWeapon(Slot); });
	SetActiveSlot(First ? *First : INDEX_NONE);
}

void UActiveWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, ActiveSlot);
}
