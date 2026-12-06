// HUD ammo counter (UMG wrapper, MVP), in a frame: SAmmoReserveCounter shows the reserve per ammo kind
// (UAmmoReserve_Presenter, model UAmmoReserveComponent); under it SReceiverSlotBars shows the grenade / shield slots
// (UReceiverSlots_Presenter, model UReceiverSlotsStatusComponent) - full bar when ready, refilling in the danger colour
// while cooling down, the capacity left of a raised shield, hidden without a working receiver. Both models come from the
// owning player's pawn. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "AmmoCounterWidget.generated.h"

class SAmmoReserveCounter;
class SReceiverSlotBars;
class UAmmoReserve_Presenter;
class UReceiverSlots_Presenter;

UCLASS()
class TYPICALSHOOTER_API UAmmoCounterWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Counter;

	/** Font of the grenade / shield labels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont SlotFontRole = EHudFont::Small;

	/** Grenade / shield bar size in screen pixels (inside the frame). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector2D SlotBarSize = FVector2D(120.f, 6.f);

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAmmoReserve_Presenter> ReservePresenter;

	UPROPERTY(Transient)
	TObjectPtr<UReceiverSlots_Presenter> SlotsPresenter;

	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SAmmoReserveCounter> ReserveView;
	TSharedPtr<SReceiverSlotBars> SlotsView;
};
