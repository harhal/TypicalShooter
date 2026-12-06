// HUD ammo counter (UMG wrapper, MVP): SAmmoReserveCounter shows the reserve per ammo kind, pushed by
// UAmmoReserve_Presenter from the UAmmoReserveComponent (IAmmoReserve_Model) of the owning player's pawn. Under it, a
// bar per grenade / shield slot (ReceiverStatusDisplay::GetStatus, receiver abilities R19): full when ready, refilling
// in the danger colour while cooling down, the capacity left of a raised shield; hidden without a working receiver.
// Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "AmmoCounterWidget.generated.h"

class SAmmoReserveCounter;
class UAmmoReserve_Presenter;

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
	TSharedRef<SWidget> BuildSlotRow(EReceiverSlot ReceiverSlot, const FText& Label);
	FReceiverSlotStatus GetSlotStatus(EReceiverSlot ReceiverSlot) const;

	UPROPERTY(Transient)
	TObjectPtr<UAmmoReserve_Presenter> ReservePresenter;

	FHudBarStyle BarStyle;
	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SAmmoReserveCounter> ReserveView;
};
