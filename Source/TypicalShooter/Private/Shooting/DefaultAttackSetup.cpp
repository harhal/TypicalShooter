#include "Shooting/DefaultAttackSetup.h"

UPrimaryAttackAbility::UPrimaryAttackAbility()
{
	Slot = EAttackSlot::Primary;
}

UShotgunAttackAbility::UShotgunAttackAbility()
{
	Slot = EAttackSlot::Primary;
	Pattern.Offsets = {
		FVector2D(0.f, 0.f),
		FVector2D(3.f, 0.f), FVector2D(1.5f, 2.6f), FVector2D(-1.5f, 2.6f),
		FVector2D(-3.f, 0.f), FVector2D(-1.5f, -2.6f), FVector2D(1.5f, -2.6f) };
}
