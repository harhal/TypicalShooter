#include "Enemies/Types/ImpDroneMode.h"

EImpDroneMode ImpDroneModes::Next(const FInput& In)
{
	switch (In.Mode)
	{
	case EImpDroneMode::Stealth:
		return In.bDamaged || In.DistanceToTarget < In.ActivateDistance ? EImpDroneMode::Active : EImpDroneMode::Stealth;
	case EImpDroneMode::Active:
		return In.bMayAttack && In.DistanceToTarget <= In.DashDistance ? EImpDroneMode::Dash : EImpDroneMode::Active;
	default:
		return In.Mode;
	}
}
