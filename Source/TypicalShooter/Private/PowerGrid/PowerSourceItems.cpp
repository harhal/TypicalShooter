#include "PowerGrid/PowerSourceItems.h"

#include "ItemFragment.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "UI/Style/ItemIcons.h"

#define LOCTEXT_NAMESPACE "PowerSourceItems"

namespace PowerSourceItemsPrivate
{
	FInventoryItemManifest WithInfo(FInventoryItemManifest Manifest, const FText& Name, const FText& Description)
	{
		FInfo_ItemFragment Info;
		Info.DisplayName = Name;
		Info.Description = Description;
		Info.Icon = ItemIcons::Find(ItemIcons::ForName(Name.ToString()));
		Manifest.Fragments.Insert(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info), 0);
		return Manifest;
	}

	FInventoryItemManifest Converter(const int32 Power, const int32 Capacity, const EPowerSourceRefill Refill, const float RefillTime,
		const FText& Name, const FText& Description)
	{
		FPowerGrid_ItemFragment Fragment;
		Fragment.ItemType = EPowerItemType::Source;
		Fragment.Source.Power = Power;
		Fragment.Source.Capacity = Capacity;
		Fragment.Source.Refill = Refill;
		Fragment.Source.RefillTime = RefillTime;
		Fragment.Source.HealthCostPercent = 5.f;
		Fragment.Source.ItemsPerRefill = 1;
		FInventoryItemManifest Manifest;
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerGrid_ItemFragment>(Fragment));
		return WithInfo(Manifest, Name, Description);
	}

	FInventoryItemManifest Resource(const EPowerResourceKind Kind, const FText& Name, const FText& Description)
	{
		FPowerResource_ItemFragment Fragment;
		Fragment.Kind = Kind;
		FInventoryItemManifest Manifest;
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerResource_ItemFragment>(Fragment));
		return WithInfo(Manifest, Name, Description);
	}
}

FInventoryItemManifest PowerSourceItems::MakePainConverter()
{
	return PowerSourceItemsPrivate::Converter(1, 4, EPowerSourceRefill::Pain, 1.5f, LOCTEXT("PainName", "Pain Converter"),
		LOCTEXT("PainDescription", "Power source: 1 power, 4 charges. Empty, it takes 5% of your health and refills in 1.5 s."));
}

FInventoryItemManifest PowerSourceItems::MakeEnergyConverter()
{
	return PowerSourceItemsPrivate::Converter(2, 6, EPowerSourceRefill::Battery, 2.f, LOCTEXT("EnergyName", "Energy Converter"),
		LOCTEXT("EnergyDescription", "Power source: 2 power, 6 charges. Empty, it drains a charged battery and refills in 2 s."));
}

FInventoryItemManifest PowerSourceItems::MakeSoulConverter()
{
	return PowerSourceItemsPrivate::Converter(3, 10, EPowerSourceRefill::Soul, 1.f, LOCTEXT("SoulConverterName", "Soul Converter"),
		LOCTEXT("SoulConverterDescription", "Power source: 3 power, 10 charges. Empty, it consumes a soul and refills in 1 s."));
}

FInventoryItemManifest PowerSourceItems::MakeBattery()
{
	return PowerSourceItemsPrivate::Resource(EPowerResourceKind::Battery, LOCTEXT("BatteryName", "Battery"),
		LOCTEXT("BatteryDescription", "Charge for an energy converter. Stays in the inventory once drained."));
}

FInventoryItemManifest PowerSourceItems::MakeSoul()
{
	return PowerSourceItemsPrivate::Resource(EPowerResourceKind::Soul, LOCTEXT("SoulName", "Soul"),
		LOCTEXT("SoulDescription", "Fuel for a soul converter, consumed whole."));
}

#undef LOCTEXT_NAMESPACE
