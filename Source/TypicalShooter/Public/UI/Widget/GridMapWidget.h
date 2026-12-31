// Combat HUD (UMG wrapper, MVP): the map of the inventory grid in a frame with the word for "plasmed" under it (IchorAndBomb R19, R25, R27).
// Presenter UGridMap_Presenter, model UGridMapStatusComponent on the owning player's pawn, view SGridMap.

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "GridMapWidget.generated.h"

class SGridMap;
class UGridMap_Presenter;

UCLASS()
class TYPICALSHOOTER_API UGridMapWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Small;

	/** Null until the widget is built. */
	TSharedPtr<SGridMap> GetView() const { return View; }
	EVisibility GetStatusVisibility() const;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UGridMap_Presenter> Presenter;

	/** Frame behind the map; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SGridMap> View;
};
