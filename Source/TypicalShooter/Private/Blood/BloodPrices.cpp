#include "Blood/BloodPrices.h"

bool FBloodPrices::IsComplete() const
{
	return FMath::Min(FMath::Min3(Wound, Bite, Donation), FMath::Min(Injection, Station)) > 0.f;
}

bool FBloodPrices::IsAlwaysALoss() const
{
	return FMath::Max(Injection, Station) < FMath::Min3(Wound, Bite, Donation);
}
