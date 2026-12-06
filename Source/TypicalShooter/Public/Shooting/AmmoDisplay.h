// Text of the HUD ammo counter: the character's reserve per ammo kind (attacks have no clips, power grid R9a).

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/AmmoReserve_Model.h"

class UAbilitySystemComponent;

namespace AmmoDisplay
{
	/** Non-empty reserves of Asc in ShootingTags::GetAmmoTypes() order. */
	TYPICALSHOOTER_API TArray<FHudAmmoReserve> GetReserves(const UAbilitySystemComponent& Asc);

	/** "Bullet: 120\nParticle: 24": one line per reserve. */
	TYPICALSHOOTER_API FText FormatReserves(const TArray<FHudAmmoReserve>& Reserves);

	/** FormatReserves(GetReserves(Asc)). */
	TYPICALSHOOTER_API FText GetReserveText(const UAbilitySystemComponent& Asc);
}
