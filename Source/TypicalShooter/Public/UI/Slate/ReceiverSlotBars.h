// Combat HUD receiver slot bars view (IReceiverSlots_View): a row per slot (weapon, grenade, shield) - label, status text
// (magazine "8/12" / "RELOAD" / "NO POWER", power sources R14) and pixel bar coloured by state
// (HudColors::ForReceiverSlot); collapsed while the slot is hidden. Between pushes a cooldown's fill grows by its
// FillRate on its own, so the presenter does not have to push every frame.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/ReceiverSlots_View.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class TYPICALSHOOTER_API SReceiverSlotBars : public SCompoundWidget, public IReceiverSlots_View
{
public:
	SLATE_BEGIN_ARGS(SReceiverSlotBars) : _FontRole(EHudFont::Small), _BarSize(120.f, 6.f) {}
		/** Font of the slot labels. */
		SLATE_ARGUMENT(EHudFont, FontRole)
		/** Bar size in screen pixels (inside the frame). */
		SLATE_ARGUMENT(FVector2D, BarSize)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetSlot(EReceiverSlot Slot, const FReceiverSlotStatus& Status) override;

	/** Fill shown at Now (FPlatformTime::Seconds): the pushed fill advanced by its rate, clamped to 1. */
	float GetDisplayedFraction(EReceiverSlot Slot, double Now) const;
	/** When the status of Slot was last pushed (FPlatformTime::Seconds), 0 if never. */
	double GetPushTime(EReceiverSlot Slot) const;
	FSlateColor GetColor(EReceiverSlot Slot) const;
	EVisibility GetRowVisibility(EReceiverSlot Slot) const;
	/** Status text of Slot: weapon rounds "8/12" or "RELOAD", "NO POWER"; empty otherwise (the bar tells the rest). */
	FText GetStatusText(EReceiverSlot Slot) const;

private:
	struct FShownSlot
	{
		FReceiverSlotStatus Status;
		double PushTime = 0.0;
	};

	TSharedRef<SWidget> BuildRow(EReceiverSlot Slot, const FText& Label, const FArguments& InArgs);
	FShownSlot Find(EReceiverSlot Slot) const;

	TMap<EReceiverSlot, FShownSlot> Slots;
	FHudBarStyle BarStyle;
};
