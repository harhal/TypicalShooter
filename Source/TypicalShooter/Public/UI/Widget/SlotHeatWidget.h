// Combat HUD (UMG wrapper, MVP): the weapons, the shield, the dodge and the rebirth of the inventory's slots, in a frame - heat, jams and
// readiness (USlotHeat_Presenter, model USlotHeatStatusComponent on the owning player's pawn, view SSlotHeatBars; ItemUpgrades R40).

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "SlotHeatWidget.generated.h"

class SSlotHeatBars;
class USlotHeat_Presenter;

UCLASS()
class TYPICALSHOOTER_API USlotHeatWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Small;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USlotHeat_Presenter> Presenter;

	/** Frame behind the rows; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SSlotHeatBars> View;
};
