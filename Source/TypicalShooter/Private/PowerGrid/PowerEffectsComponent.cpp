#include "PowerGrid/PowerEffectsComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/PowerGridComponent.h"
#include "Stats/StatBonusEffect.h"

namespace PowerEffectsPrivate
{
	constexpr int32 NumStats = static_cast<int32>(ECharacterStat::Count);

	const FPowerEffects_ItemFragment* FindFragment(const UInventoryItem* Item)
	{
		const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
		return Manifest ? Manifest->GetFragmentOfType<FPowerEffects_ItemFragment>() : nullptr;
	}

	/** Calls Function(StepIndex, Step) for every reached step of Item: threshold <= power fed to it (R13). */
	template <typename FunctionType>
	void ForEachReachedStep(const UPowerGridComponent& Grid, const UInventoryItem* Item, FunctionType&& Function)
	{
		const FPowerEffects_ItemFragment* Fragment = FindFragment(Item);
		if (!Fragment)
		{
			return;
		}
		const int32 Power = Grid.GetItemPower(Item);
		for (int32 Index = 0; Index < Fragment->Effects.Num(); ++Index)
		{
			if (Fragment->Effects[Index].Threshold <= Power)
			{
				Function(Index, Fragment->Effects[Index]);
			}
		}
	}
}

UPowerEffectsComponent::UPowerEffectsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPowerEffectsComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UPowerGridComponent* Grid = Owner ? Owner->FindComponentByClass<UPowerGridComponent>() : nullptr;
	UAbilitySystemComponent* AscPtr = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!Grid || !AscPtr || !Owner->HasAuthority())
	{
		return;
	}
	PowerGrid = Grid;
	Asc = AscPtr;
	GridChangedHandle = Grid->GetPowerGridChangedDelegate().AddUObject(this, &ThisClass::HandleGridChanged);
	Sync();
}

void UPowerEffectsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPowerGridComponent* Grid = PowerGrid.Get())
	{
		Grid->GetPowerGridChangedDelegate().Remove(GridChangedHandle);
	}
	RemoveAll();
	Super::EndPlay(EndPlayReason);
}

void UPowerEffectsComponent::HandleGridChanged(UPowerGridComponent* Grid)
{
	Sync();
}

void UPowerEffectsComponent::Sync()
{
	UAbilitySystemComponent* AscPtr = Asc.Get();
	const UPowerGridComponent* Grid = PowerGrid.Get();
	if (AscPtr && Grid)
	{
		SyncCharacterEffects(*AscPtr, *Grid);
		SyncStatBonuses(*AscPtr, *Grid);
	}
}

void UPowerEffectsComponent::SyncCharacterEffects(UAbilitySystemComponent& InAsc, const UPowerGridComponent& Grid)
{
	// Steps that stay reached keep their effect: removing and re-applying could clamp e.g. health.
	TMap<FStepKey, FActiveGameplayEffectHandle> Next;
	const UInventoryComponent* Inventory = Grid.GetInventory();
	const TArray<TPair<UInventoryItem*, FHhAxialCoord>> Placed = Inventory ? Inventory->GetPlacedItems() : TArray<TPair<UInventoryItem*, FHhAxialCoord>>();
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Entry : Placed)
	{
		UInventoryItem* Item = Entry.Key;
		PowerEffectsPrivate::ForEachReachedStep(Grid, Item, [&](const int32 Index, const FPowerThresholdEffect& Step)
		{
			if (!Step.CharacterEffect)
			{
				return;
			}
			const FStepKey Key(Item, Index);
			FActiveGameplayEffectHandle Handle;
			if (!CharacterEffects.RemoveAndCopyValue(Key, Handle))
			{
				FGameplayEffectContextHandle Context = InAsc.MakeEffectContext();
				Context.AddSourceObject(Item);
				Handle = InAsc.ApplyGameplayEffectToSelf(Step.CharacterEffect.GetDefaultObject(), Step.CharacterEffectLevel, Context);
			}
			Next.Add(Key, Handle);
		});
	}
	for (const TPair<FStepKey, FActiveGameplayEffectHandle>& Stale : CharacterEffects)
	{
		InAsc.RemoveActiveGameplayEffect(Stale.Value);
	}
	CharacterEffects = MoveTemp(Next);
}

UPowerEffectsComponent::FBonusTable UPowerEffectsComponent::CollectStatBonuses(const UPowerGridComponent& Grid)
{
	using namespace PowerEffectsPrivate;
	FBonusTable Bonuses;
	Bonuses.SetNumZeroed(NumStats);
	const UInventoryComponent* Inventory = Grid.GetInventory();
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Entry : Inventory ? Inventory->GetPlacedItems() : TArray<TPair<UInventoryItem*, FHhAxialCoord>>())
	{
		// Only the power fed to the item itself counts, not the receivers it feeds (R8).
		ForEachReachedStep(Grid, Entry.Key, [&Bonuses](int32, const FPowerThresholdEffect& Step)
		{
			for (const FCharacterStatBonus& Bonus : Step.StatBonuses)
			{
				Bonuses[static_cast<int32>(Bonus.Stat)] += Bonus.Value;
			}
		});
	}
	return Bonuses;
}

void UPowerEffectsComponent::SyncStatBonuses(UAbilitySystemComponent& InAsc, const UPowerGridComponent& Grid)
{
	if (!InAsc.HasAttributeSetForAttribute(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::WeaponDamage)))
	{
		return;
	}
	FBonusTable Bonuses = CollectStatBonuses(Grid);
	if (Bonuses == AppliedBonuses)
	{
		return;
	}
	if (StatBonusHandle.IsValid())
	{
		InAsc.RemoveActiveGameplayEffect(StatBonusHandle);
		StatBonusHandle.Invalidate();
	}
	AppliedBonuses = MoveTemp(Bonuses);
	if (AppliedBonuses.ContainsByPredicate([](const float Value) { return Value != 0.f; }))
	{
		ApplyStatBonuses(InAsc);
	}
}

void UPowerEffectsComponent::ApplyStatBonuses(UAbilitySystemComponent& InAsc)
{
	const FGameplayEffectSpecHandle Spec = InAsc.MakeOutgoingSpec(UStatBonusEffect::StaticClass(), 1.f, InAsc.MakeEffectContext());
	// Every magnitude is set (zeros included): an unset SetByCaller logs an error.
	for (int32 Index = 0; Index < PowerEffectsPrivate::NumStats; ++Index)
	{
		Spec.Data->SetSetByCallerMagnitude(UStatBonusEffect::GetMagnitudeName(static_cast<ECharacterStat>(Index)), AppliedBonuses[Index]);
	}
	StatBonusHandle = InAsc.ApplyGameplayEffectSpecToSelf(*Spec.Data);
}

void UPowerEffectsComponent::RemoveAll()
{
	UAbilitySystemComponent* AscPtr = Asc.Get();
	if (!AscPtr)
	{
		return;
	}
	for (const TPair<FStepKey, FActiveGameplayEffectHandle>& Applied : CharacterEffects)
	{
		AscPtr->RemoveActiveGameplayEffect(Applied.Value);
	}
	CharacterEffects.Reset();
	if (StatBonusHandle.IsValid())
	{
		AscPtr->RemoveActiveGameplayEffect(StatBonusHandle);
		StatBonusHandle.Invalidate();
	}
	AppliedBonuses.Reset();
}
