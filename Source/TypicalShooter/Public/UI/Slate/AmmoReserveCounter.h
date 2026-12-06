// Combat HUD ammo reserve view (IAmmoReserve_View): "Bullet: 120\nParticle: 24" in the counter font and the player's
// colour. Shows what the presenter last pushed.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/AmmoReserve_View.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class TYPICALSHOOTER_API SAmmoReserveCounter : public SCompoundWidget, public IAmmoReserve_View
{
public:
	SLATE_BEGIN_ARGS(SAmmoReserveCounter) : _FontRole(EHudFont::Counter) {}
		SLATE_ARGUMENT(EHudFont, FontRole)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetReserves(const TArray<FHudAmmoReserve>& Reserves) override;

	FText GetText() const { return Text; }

private:
	FText Text;
};
