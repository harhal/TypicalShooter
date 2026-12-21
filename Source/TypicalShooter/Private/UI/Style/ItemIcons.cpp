#include "UI/Style/ItemIcons.h"

#include "Engine/Texture2D.h"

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
