#include "Shooting/HealthDisplay.h"

FText HealthDisplay::FormatHealth(const FText& Format, const float Health, const float Max)
{
	const FNumberFormattingOptions& Plain = FNumberFormattingOptions::DefaultNoGrouping();
	return FText::Format(Format, FText::AsNumber(FMath::CeilToInt32(Health), &Plain), FText::AsNumber(FMath::RoundToInt32(Max), &Plain));
}

float HealthDisplay::GetFraction(const float Health, const float Max)
{
	return Max > 0.f ? FMath::Clamp(Health / Max, 0.f, 1.f) : 0.f;
}
