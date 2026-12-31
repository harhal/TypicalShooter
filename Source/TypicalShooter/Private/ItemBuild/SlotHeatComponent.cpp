#include "ItemBuild/SlotHeatComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

USlotHeatComponent::USlotHeatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void USlotHeatComponent::OnRegister()
{
	Super::OnRegister();
	if (!Builds.IsValid())
	{
		SetBuilds(GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr);
	}
}

void USlotHeatComponent::OnUnregister()
{
	SetBuilds(nullptr);
	Super::OnUnregister();
}

void USlotHeatComponent::SetBuilds(UItemBuildComponent* InBuilds)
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

void USlotHeatComponent::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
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
		FSlotHeat& Heat = Heats[Slot];
		bChanged |= UpdateCooling(Slot, Now);
		const float Limit = GetLimit(Slot);
		if (Limit > 0.f && Heat.GetHeat(Now) > Limit)
		{
			Heat.Add(Now, 0.f, Limit);
			bChanged = true;
		}
	}
	if (bChanged)
	{
		NotifyChanged();
	}
}

void USlotHeatComponent::NotifyChanged()
{
	ChangedDelegate.Broadcast();
	if (GetOwner()->HasAuthority())
	{
		UpdateJams();
	}
}

void USlotHeatComponent::UpdateJams()
{
	TOptional<float> Soonest;
	TArray<int32> Changed;
	for (int32 Slot = 0; Slot < Heats.Num(); ++Slot)
	{
		const bool bJammed = IsJammed(Slot);
		if (bJammed != JammedSlots.Contains(Slot))
		{
			Changed.Add(Slot);
		}
		if (const TOptional<float> Cold = bJammed ? GetTimeToCold(Slot) : TOptional<float>())
		{
			Soonest = FMath::Min(Soonest.Get(*Cold), *Cold);
		}
	}
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(ColdTimer);
	if (Soonest)
	{
		Timers.SetTimer(ColdTimer, this, &ThisClass::UpdateJams, FMath::Max(*Soonest, UE_KINDA_SMALL_NUMBER));
	}
	// All of it is known before anybody hears: a listener may heat a slot.
	for (const int32 Slot : Changed)
	{
		IsJammed(Slot) ? (void)JammedSlots.Add(Slot) : (void)JammedSlots.Remove(Slot);
	}
	for (const int32 Slot : Changed)
	{
		JamDelegate.Broadcast(Slot, JammedSlots.Contains(Slot));
	}
}

bool USlotHeatComponent::UpdateCooling(const int32 Slot, const double Now)
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	// Without an item the heat stays (R21).
	const float Active = Slot == ActivelyCooledSlot ? ActiveCooling : 0.f;
	const float Cooling = Values ? Values->Get(ItemBuildTags::Item_Property_Cooling) + Active : 0.f;
	if (!Heats.IsValidIndex(Slot) || Heats[Slot].GetCooling() == Cooling)
	{
		return false;
	}
	Heats[Slot].SetCooling(Now, Cooling);
	return true;
}

void USlotHeatComponent::SetActiveCooling(const int32 Slot, const float Rate)
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || (ActivelyCooledSlot == Slot && ActiveCooling == Rate))
	{
		return;
	}
	const int32 Previous = ActivelyCooledSlot;
	ActivelyCooledSlot = Slot;
	ActiveCooling = Rate;
	const double Now = GetServerTime();
	UpdateCooling(Previous, Now);
	UpdateCooling(Slot, Now);
	NotifyChanged();
}

bool USlotHeatComponent::CanOverheat(const int32 Slot) const
{
	const FSlotOverheat& Rules = GetDefault<UItemBuildSettings>()->Overheat;
	const float Limit = GetLimit(Slot);
	const float Share = Limit > 0.f ? GetHeat(Slot) / Limit : 0.f;
	return IsJammed(Slot) && !HasOverheated(Slot) && Share <= Rules.From && Share >= Rules.To;
}

bool USlotHeatComponent::HasOverheated(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) && Heats[Slot].IsOverheated(GetServerTime());
}

bool USlotHeatComponent::PressOverheat(const int32 Slot)
{
	const AActor* Owner = GetOwner();
	if (!Owner || !CanOverheat(Slot))
	{
		return false;
	}
	if (Owner->HasAuthority())
	{
		return AcceptOverheat(Slot);
	}
	ServerOverheat(Slot);
	DropHeat(Slot); // seen at once; the server's state replaces it
	return true;
}

bool USlotHeatComponent::AcceptOverheat(const int32 Slot)
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !IsJammed(Slot) || HasOverheated(Slot))
	{
		return false;
	}
	const float Lost = DropHeat(Slot);
	OverheatDelegate.Broadcast(Slot, Lost);
	return true;
}

void USlotHeatComponent::ServerOverheat_Implementation(const int32 Slot)
{
	AcceptOverheat(Slot);
}

float USlotHeatComponent::DropHeat(const int32 Slot)
{
	const float Before = GetHeat(Slot);
	Heats[Slot].Overheat(GetServerTime(), GetLimit(Slot) * GetDefault<UItemBuildSettings>()->Overheat.Loss);
	NotifyChanged();
	return Before - GetHeat(Slot);
}

TOptional<float> USlotHeatComponent::GetTimeToCold(const int32 Slot) const
{
	const float Cooling = GetCooling(Slot);
	return Cooling > 0.f ? GetHeat(Slot) / Cooling : TOptional<float>();
}

float USlotHeatComponent::GetCooling(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) ? Heats[Slot].GetCooling() : 0.f;
}

bool USlotHeatComponent::AddHeat(const int32 Slot, const float Amount)
{
	const AActor* Owner = GetOwner();
	const float Limit = GetLimit(Slot);
	if (!Owner || !Owner->HasAuthority() || !Heats.IsValidIndex(Slot) || Limit <= 0.f || Amount < 0.f || IsJammed(Slot))
	{
		return false;
	}
	Heats[Slot].Add(GetServerTime(), Amount, Limit);
	NotifyChanged();
	return true;
}

float USlotHeatComponent::GetHeat(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) ? Heats[Slot].GetHeat(GetServerTime()) : 0.f;
}

bool USlotHeatComponent::IsJammed(const int32 Slot) const
{
	return Heats.IsValidIndex(Slot) && Heats[Slot].IsJammed(GetServerTime());
}

float USlotHeatComponent::GetRoom(const int32 Slot) const
{
	return IsJammed(Slot) ? 0.f : FMath::Max(GetLimit(Slot) - GetHeat(Slot), 0.f);
}

float USlotHeatComponent::GetLimit(const int32 Slot) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	return Values ? Values->Get(ItemBuildTags::Item_Property_MaxHeat) : 0.f;
}

double USlotHeatComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void USlotHeatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, Heats);
	DOREPLIFETIME(ThisClass, ActivelyCooledSlot);
}
