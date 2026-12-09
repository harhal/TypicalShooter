#include "UI/Style/ItemIcons.h"

#include "Engine/Texture2D.h"
#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "PowerGrid/DefaultLoadout.h"

namespace ItemIconsDetail
{
	struct FIconRule
	{
		const TCHAR* Key; // contained in the display name (case-insensitive); more specific rules first
		const TCHAR* Icon;
	};

	constexpr FIconRule Rules[] = {
		{TEXT("Pain Converter"), TEXT("PainConverter")},
		{TEXT("Energy Converter"), TEXT("EnergyConverter")},
		{TEXT("Soul Converter"), TEXT("SoulConverter")},
		{TEXT("Battery"), TEXT("Battery")},
		{TEXT("Soul"), TEXT("Soul")},
		{TEXT("Grenade Receiver"), TEXT("GrenadeReceiver")},
		{TEXT("Shield"), TEXT("ShieldReceiver")},
		{TEXT("Shotgun"), TEXT("ShotgunReceiver")},
		{TEXT("Rifle"), TEXT("RifleReceiver")},
		{TEXT("Medkit"), TEXT("Medkit")},
		{TEXT("Ammo"), TEXT("Ammo")},
		{TEXT("Grenade"), TEXT("Grenade")},
		{TEXT("Armor"), TEXT("Armor")},
		{TEXT("Scope"), TEXT("Scope")},
		{TEXT("Core"), TEXT("Core")},
		{TEXT("Bent"), TEXT("ConduitBent")},
		{TEXT("Conduit"), TEXT("ConduitStraight")},
		{TEXT("Amplifier"), TEXT("Amplifier")},
		{TEXT("Scrap"), TEXT("Scrap")},
		{TEXT("Sulfur"), TEXT("Sulfur")},
		{TEXT("Gossip"), TEXT("Gossip")},
	};
}

FString ItemIcons::ForName(const FString& DisplayName)
{
	// Asset paths run the words together ("DA_Loot_EnergyConverter"): compare without spaces too.
	const FString Joined = DisplayName.Replace(TEXT(" "), TEXT(""));
	for (const ItemIconsDetail::FIconRule& Rule : ItemIconsDetail::Rules)
	{
		const FString Key = FString(Rule.Key).Replace(TEXT(" "), TEXT(""));
		if (DisplayName.Contains(Rule.Key, ESearchCase::IgnoreCase) || Joined.Contains(Key, ESearchCase::IgnoreCase))
		{
			return Rule.Icon;
		}
	}
	return FString();
}

UTexture2D* ItemIcons::Find(const FString& Name)
{
	if (Name.IsEmpty())
	{
		return nullptr;
	}
	const FString Path = FString::Printf(TEXT("%s/T_Icon_%s.T_Icon_%s"), Folder, *Name, *Name);
	return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

bool ItemIcons::AssignIcon(FInventoryItemManifest& Manifest)
{
	for (TInstancedStruct<FItemFragment>& Fragment : Manifest.Fragments)
	{
		if (FInfo_ItemFragment* Info = Fragment.GetMutablePtr<FInfo_ItemFragment>())
		{
			UTexture2D* Icon = Find(ForName(Info->DisplayName.ToString()));
			if (Icon && Info->Icon != Icon)
			{
				Info->Icon = Icon;
				return true;
			}
			return false;
		}
	}
	return false;
}

TArray<FStartingInventoryItem>* ItemIcons::GetStartingItems(UObject& Character)
{
	const FArrayProperty* Property = CastField<FArrayProperty>(Character.GetClass()->FindPropertyByName(TEXT("StartingItems")));
	const FStructProperty* Inner = Property ? CastField<FStructProperty>(Property->Inner) : nullptr;
	if (!Inner || Inner->Struct != FStartingInventoryItem::StaticStruct())
	{
		return nullptr;
	}
	return Property->ContainerPtrToValuePtr<TArray<FStartingInventoryItem>>(&Character);
}
