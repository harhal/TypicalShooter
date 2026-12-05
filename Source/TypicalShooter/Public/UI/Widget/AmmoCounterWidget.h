// HUD ammo counter: the owning player's reserve per ammo kind (AmmoDisplay::GetReserveText) and, under it, the state of
// the grenade / shield slots (ReceiverStatusDisplay, receiver abilities R19), read every frame from the pawn.
// Font and colour (the player's) from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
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

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FText GetText() const;

	TSharedPtr<STextBlock> Text;
};
