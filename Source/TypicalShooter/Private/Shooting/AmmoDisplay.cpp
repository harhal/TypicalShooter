#include "Shooting/AmmoDisplay.h"

#include "AbilitySystemComponent.h"
#include "Shooting/AmmoAttributeSet.h"
#include "Shooting/ShootingTags.h"

#define LOCTEXT_NAMESPACE "AmmoDisplay"

TArray<FHudAmmoReserve> AmmoDisplay::GetReserves(const UAbilitySystemComponent& Asc)
{
	TArray<FHudAmmoReserve> Reserves;
	for (const FGameplayTag& AmmoType : ShootingTags::GetAmmoTypes())
	{
		const FGameplayAttribute Reserve = UAmmoAttributeSet::GetReserveAttribute(AmmoType);
		const int32 Amount = Reserve.IsValid() && Asc.HasAttributeSetForAttribute(Reserve)
			? FMath::FloorToInt32(Asc.GetNumericAttribute(Reserve)) : 0;
		if (Amount > 0)
		{
			FString Kind = AmmoType.ToString();
			Kind.Split(TEXT("."), nullptr, &Kind, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			Reserves.Add({ FText::FromString(Kind), Amount });
		}
	}
	return Reserves;
}

FText AmmoDisplay::FormatReserves(const TArray<FHudAmmoReserve>& Reserves)
{
	TArray<FText> Lines;
	for (const FHudAmmoReserve& Reserve : Reserves)
	{
		Lines.Add(FText::Format(LOCTEXT("Line", "{0}: {1}"), Reserve.Kind, FText::AsNumber(Reserve.Amount)));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

FText AmmoDisplay::GetReserveText(const UAbilitySystemComponent& Asc)
{
	return FormatReserves(GetReserves(Asc));
}

#undef LOCTEXT_NAMESPACE
