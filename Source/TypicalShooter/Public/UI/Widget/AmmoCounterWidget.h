// HUD power counter (UMG wrapper, MVP), in a frame: SPowerSourceList shows every power source with charges - charges,
// refill progress or the resource it lacks (UPowerSources_Presenter, model UPowerSourcesStatusComponent; power sources
// R13); under it SReceiverSlotBars shows the grenade / shield slots (UReceiverSlots_Presenter, model
// UReceiverSlotsStatusComponent) - full bar when ready, refilling in the danger colour while cooling down, the capacity
// left of a raised shield, hidden without a working receiver; under them SSlotHeatBars shows the heat of the weapons and the
// shield (USlotHeat_Presenter, model USlotHeatStatusComponent; ItemUpgrades R40). The models come from the owning player's pawn. Font and
// colours from the HUD style. (The class keeps its old name: BP_HUD places it as AmmoCounter.)

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "AmmoCounterWidget.generated.h"

class SPowerSourceList;
class SReceiverSlotBars;
class SSlotHeatBars;
class UPowerSources_Presenter;
class UReceiverSlots_Presenter;
class USlotHeat_Presenter;

UCLASS()
class TYPICALSHOOTER_API UAmmoCounterWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	/** Font of the power source rows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Small;

	/** Font of the grenade / shield labels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont SlotFontRole = EHudFont::Small;

	/** Grenade / shield / power source bar size in screen pixels (inside the frame). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector2D SlotBarSize = FVector2D::ZeroVector;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPowerSources_Presenter> SourcesPresenter;

	UPROPERTY(Transient)
	TObjectPtr<UReceiverSlots_Presenter> SlotsPresenter;

	UPROPERTY(Transient)
	TObjectPtr<USlotHeat_Presenter> HeatPresenter;

	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SPowerSourceList> SourcesView;
	TSharedPtr<SReceiverSlotBars> SlotsView;
	TSharedPtr<SSlotHeatBars> HeatView;
};
