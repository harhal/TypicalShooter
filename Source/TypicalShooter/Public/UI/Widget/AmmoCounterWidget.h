// HUD ammo counter: the owning player's reserve per ammo kind (AmmoDisplay::GetReserveText) and, under it, a bar per
// grenade / shield slot (ReceiverStatusDisplay::GetStatus, receiver abilities R19): full when ready, refilling in the
// danger colour while cooling down, the capacity left of a raised shield; hidden without a working receiver.
// Read every frame from the pawn. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "AmmoCounterWidget.generated.h"

class STextBlock;

UCLASS()
class TYPICALSHOOTER_API UAmmoCounterWidget : public UWidget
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

private:
	TSharedRef<SWidget> BuildSlotRow(EReceiverSlot ReceiverSlot, const FText& Label);
	FReceiverSlotStatus GetSlotStatus(EReceiverSlot ReceiverSlot) const;
	FText GetText() const;

	FHudBarStyle BarStyle;
	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<STextBlock> Text;
};
