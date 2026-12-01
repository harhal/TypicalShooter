#include "Stats/CharacterStatsAttributeSet.h"

#include "Net/UnrealNetwork.h"

namespace CharacterStatsAttributeSetPrivate
{
	constexpr int32 NumStats = static_cast<int32>(ECharacterStat::Count);
	using FTable = TStaticArray<FGameplayAttribute, NumStats>;

	/** Attributes by stat, found by property name = enum name. */
	const FTable& GetTable()
	{
		static const FTable Table = []
		{
			FTable Result;
			const UEnum* StatEnum = StaticEnum<ECharacterStat>();
			for (int32 Index = 0; Index < NumStats; ++Index)
			{
				const FString Name = StatEnum->GetNameStringByValue(Index);
				FProperty* Property = FindFProperty<FProperty>(UCharacterStatsAttributeSet::StaticClass(), *Name);
				checkf(Property, TEXT("UCharacterStatsAttributeSet is missing attribute %s"), *Name);
				Result[Index] = FGameplayAttribute(Property);
			}
			return Result;
		}();
		return Table;
	}
}

FGameplayAttribute UCharacterStatsAttributeSet::GetAttribute(const ECharacterStat Stat)
{
	const int32 Index = static_cast<int32>(Stat);
	return Index >= 0 && Index < CharacterStatsAttributeSetPrivate::NumStats
		? CharacterStatsAttributeSetPrivate::GetTable()[Index] : FGameplayAttribute();
}

void UCharacterStatsAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCharacterStatsAttributeSet, WeaponDamage);
	DOREPLIFETIME(UCharacterStatsAttributeSet, FireRate);
	DOREPLIFETIME(UCharacterStatsAttributeSet, CritChance);
	DOREPLIFETIME(UCharacterStatsAttributeSet, Accuracy);
	DOREPLIFETIME(UCharacterStatsAttributeSet, GrenadeDamage);
	DOREPLIFETIME(UCharacterStatsAttributeSet, GrenadeRadius);
	DOREPLIFETIME(UCharacterStatsAttributeSet, GrenadeCooldown);
	DOREPLIFETIME(UCharacterStatsAttributeSet, ShieldStrength);
	DOREPLIFETIME(UCharacterStatsAttributeSet, ShieldDuration);
	DOREPLIFETIME(UCharacterStatsAttributeSet, ShieldCooldown);
	DOREPLIFETIME(UCharacterStatsAttributeSet, CritDamage);
	DOREPLIFETIME(UCharacterStatsAttributeSet, Armor);
}
