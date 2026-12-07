// Shared setup for power source tests: converter / battery / soul manifests and an armed character with health and
// the source refill component, in a ticking game world (no PIE).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/PowerResourceFragment.h"
#include "PowerGrid/PowerSourceRefillComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"

namespace PowerSourcesTest
{
	/** Source with Capacity charges refilled from Refill. */
	inline FInventoryItemManifest Converter(const EPowerSourceRefill Refill, const int32 Capacity, const float RefillTime = 1.f)
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Source);
		FPowerSourceParams& Source = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source;
		Source.Capacity = Capacity;
		Source.Refill = Refill;
		Source.RefillTime = RefillTime;
		return Result;
	}

	inline FInventoryItemManifest PainConverter(const int32 Capacity, const float HealthPercent, const float RefillTime)
	{
		FInventoryItemManifest Result = Converter(EPowerSourceRefill::Pain, Capacity, RefillTime);
		Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source.HealthCostPercent = HealthPercent;
		return Result;
	}

	/** Energy / soul converter taking Items per refill. */
	inline FInventoryItemManifest ItemConverter(const EPowerSourceRefill Refill, const int32 Capacity, const int32 Items)
	{
		FInventoryItemManifest Result = Converter(Refill, Capacity);
		Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source.ItemsPerRefill = Items;
		return Result;
	}

	inline FInventoryItemManifest ResourceItem(const EPowerResourceKind Kind)
	{
		FPowerResource_ItemFragment Fragment;
		Fragment.Kind = Kind;
		FInventoryItemManifest Result;
		Result.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerResource_ItemFragment>(Fragment));
		return Result;
	}

	struct FRefillFixture : PowerGridTest::FArmed
	{
		UPowerGridComponent* Grid = nullptr;
		UPowerSourceRefillComponent* Refill = nullptr;

		explicit FRefillFixture(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Character));
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 100.f);
			SetHealth(100.f);
			Refill = NewObject<UPowerSourceRefillComponent>(Character);
			Refill->RegisterComponent();
			Grid = Character->FindComponentByClass<UPowerGridComponent>();
		}

		float Health() const { return Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()); }
		void SetHealth(const float Value) const { Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), Value); }

		/** Items of Kind in the inventory; bChargedOnly counts only charged ones. */
		int32 Count(const EPowerResourceKind Kind, const bool bChargedOnly = false) const
		{
			int32 Result = 0;
			for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory->GetPlacedItems())
			{
				const FPowerResource_ItemFragment* Fragment = Placed.Key->GetItemManifest()->GetFragmentOfType<FPowerResource_ItemFragment>();
				Result += Fragment && Fragment->Kind == Kind && (!bChargedOnly || Placed.Key->GetCharge() > 0) ? 1 : 0;
			}
			return Result;
		}
	};
}

#endif
