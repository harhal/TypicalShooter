// Combat HUD boss health bar view (IBossHealth_View): the boss's name over a wide bar with a notch where each next phase begins;
// a notch behind goes out. Under it his stun (push and stun R20c). Nothing without a boss. Look: Combat HUD settings, colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/BossHealth_Model.h"
#include "UI/CombatHud/BossHealth_View.h"
#include "UI/Style/HudBar.h"
#include "Widgets/SCompoundWidget.h"

class SCanvas;
class SStunBar;

class TYPICALSHOOTER_API SBossHealthBar : public SCompoundWidget, public IBossHealth_View
{
public:
	SLATE_BEGIN_ARGS(SBossHealthBar) : _PanelBrush(nullptr) {}
		/** Owned by the caller (keeps the texture referenced); null = none. */
		SLATE_ARGUMENT(const FSlateBrush*, PanelBrush)
		/** Of the server: the stun under the health goes by it. */
		SLATE_ATTRIBUTE(double, Now)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetBoss(const FHudBoss& InBoss) override;

	bool IsShown() const;
	FText GetName() const { return Boss.Name; }
	float GetFraction() const;
	const FHudStun& GetStun() const { return Boss.Stun; }
	/** Left edges of the notches from the left end of the bar, slate units. */
	TArray<float> GetNotches() const;
	FLinearColor GetNotchColor(int32 Index) const;

private:
	void BuildNotches();

	FHudBoss Boss;
	FHudBarStyle BarStyle;
	/** Hidden without a boss; not this widget itself, whose visibility is its UMG wrapper's. */
	TSharedPtr<SWidget> Content;
	TSharedPtr<SCanvas> Notches;
	TSharedPtr<SStunBar> StunBar;
};
