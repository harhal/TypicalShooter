#include "Weapons/WeaponHeatComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Net/UnrealNetwork.h"

UWeaponHeatComponent::UWeaponHeatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UWeaponHeatComponent::OnRegister()
{
	Super::OnRegister();
	if (!Builds.IsValid())
	{
		SetBuilds(GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr);
	}
}

void UWeaponHeatComponent::OnUnregister()
{
	SetBuilds(nullptr);
	Super::OnUnregister();
}

void UWeaponHeatComponent::SetBuilds(UItemBuildComponent* InBuilds)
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

void UWeaponHeatComponent::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}
	Heats.SetNum(ChangedBuilds->GetSlotBuilds().Num());
	const double Now = GetServerTime();
	bool bChanged = false;
	for (int32 Slot = 0; Slot < Heats.Num(); ++Slot)
	{
		FWeaponHeat& Heat = Heats[Slot];
		const FItemBuildValues* Values = ChangedBuilds->GetSlotBuild(Slot)->GetValues();
		const float Cooling = Values ? Values->Get(ItemBuildTags::Item_Property_Cooling) : 0.f;
		if (Heat.GetCooling() != Cooling)
		{
			Heat.SetCooling(Now, Cooling);
			bChanged = true;
		}
		const float Limit = GetLimit(Slot);
		if (Limit > 0.f && Heat.GetHeat(Now) > Limit)
		{
			Heat.Add(Now, 0.f, Limit);
			bChanged = true;
		}
	}
	if (bChanged)
	{
		ChangedDelegate.Broadcast();
	}
}

bool UWeaponHeatComponent::AddHeat(const int32 Slot, const float Amount)
{
	const AActor* Owner = GetOwner();
	const float Limit = GetLimit(Slot);
	if (!Owner || !Owner->HasAuthority() || !Heats.IsValidIndex(Slot) || Limit <= 0.f || Amount < 0.f || IsJammed(Slot))
	{
		return false;
	}
	Heats[Slot].Add(GetServerTime(), Amount, Limit);
	ChangedDelegate.Broadcast();
	return true;
}

float UWeaponHeatComponent::GetHeat(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) ? Heats[Slot].GetHeat(GetServerTime()) : 0.f;
}

bool UWeaponHeatComponent::IsJammed(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) && Heats[Slot].IsJammed(GetServerTime());
}

float UWeaponHeatComponent::GetLimit(const int32 Slot) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	return Values ? Values->Get(ItemBuildTags::Item_Property_MaxHeat) : 0.f;
}

double UWeaponHeatComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UWeaponHeatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, Heats);
}
