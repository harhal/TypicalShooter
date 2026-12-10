// UMG wrapper of SPixelCrosshair for BP_HUD: the pixel crosshair in the player's colour (HUD style). Follows the owning
// player's pawn and shows its hit markers (UHitMarkerComponent, enemy tactics R26).

#pragma once

#include "CoreMinimal.h"
#include "UI/Widget/PawnHudWidget.h"
#include "UI/Slate/PixelCrosshair.h"
#include "CrosshairWidget.generated.h"

class SPixelCrosshair;

UCLASS()
class TYPICALSHOOTER_API UCrosshairWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FPixelCrosshairShape Shape;

	FLinearColor GetColor() const;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	void ShowHitMarker(const FHitMarker& Marker) const;

	TWeakObjectPtr<class UHitMarkerComponent> FollowedMarkers;
	FDelegateHandle MarkerHandle;

	TSharedPtr<SPixelCrosshair> Crosshair;
};
