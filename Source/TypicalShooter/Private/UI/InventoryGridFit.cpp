#include "UI/InventoryGridFit.h"

FVector2D InventoryGridFit::GetGridSize(const int32 Radius, const float HexSize)
{
	return FVector2D((2 * Radius + 1) * UE_SQRT_3, 2 * (Radius + 1) + Radius) * HexSize;
}

float InventoryGridFit::GetHexSize(const int32 Radius, const FVector2D& Available, const float MaxHexSize)
{
	const FVector2D Unit = GetGridSize(Radius, 1.f);
	const float Fitting = FMath::FloorToFloat(static_cast<float>(FMath::Min(Available.X / Unit.X, Available.Y / Unit.Y)));
	return FMath::Max(1.f, MaxHexSize > 0.f ? FMath::Min(Fitting, MaxHexSize) : Fitting);
}
