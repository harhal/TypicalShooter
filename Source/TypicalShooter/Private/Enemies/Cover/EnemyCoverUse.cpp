#include "Enemies/Cover/EnemyCoverUse.h"

EEnemyCoverUse FEnemyCoverUseByRole::Get(const EEnemyRole Role) const
{
	switch (Role)
	{
	case EEnemyRole::Flank: return Flank;
	case EEnemyRole::Cover: return Cover;
	default: return Pressure;
	}
}

bool EnemyCoverUse::WantsCover(const EEnemyCoverUse Use, const bool bThreatened)
{
	return Use == EEnemyCoverUse::Always || (Use == EEnemyCoverUse::UnderThreat && bThreatened);
}
