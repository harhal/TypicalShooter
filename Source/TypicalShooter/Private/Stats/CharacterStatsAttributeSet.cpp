#include "Stats/CharacterStatsAttributeSet.h"

#include "Net/UnrealNetwork.h"

FGameplayAttribute UCharacterStatsAttributeSet::GetArmorAttribute()
{
	static const FGameplayAttribute Attribute(FindFProperty<FProperty>(StaticClass(), GET_MEMBER_NAME_CHECKED(UCharacterStatsAttributeSet, Armor)));
	return Attribute;
}

void UCharacterStatsAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCharacterStatsAttributeSet, Armor);
}
