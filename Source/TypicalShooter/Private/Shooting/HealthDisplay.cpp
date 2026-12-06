#include "Shooting/HealthDisplay.h"

#include "AbilitySystemComponent.h"
#include "Shooting/HealthAttributeSet.h"

FText HealthDisplay::GetHealthText(const UAbilitySystemComponent& Asc)
{
	float Health = 0.f;
	float Max = 0.f;
	if (!GetHealth(Asc, Health, Max))
	{
		return FText::GetEmpty();
	}
	return FormatHealth(Health, Max);
}

bool HealthDisplay::GetHealth(const UAbilitySystemComponent& Asc, float& OutHealth, float& OutMax)
{
	if (!Asc.HasAttributeSetForAttribute(UHealthAttributeSet::GetHealthAttribute()))
	{
		return false;
	}
	OutHealth = FMath::CeilToFloat(Asc.GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()));
	OutMax = Asc.GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute());
	return true;
}

float HealthDisplay::GetFraction(const float Health, const float Max)
{
	return Max > 0.f ? FMath::Clamp(Health / Max, 0.f, 1.f) : 0.f;
}

FText HealthDisplay::FormatHealth(const float Health, const float Max)
{
	return FText::FromString(FString::Printf(TEXT("Health: %.0f / %.0f"), FMath::CeilToFloat(Health), Max));
}
