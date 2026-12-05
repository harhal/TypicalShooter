// UMG wrapper of SPixelCrosshair for BP_HUD: the pixel crosshair in the player's colour (HUD style).

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "UI/Slate/PixelCrosshair.h"
#include "CrosshairWidget.generated.h"

class SPixelCrosshair;

UCLASS()
class TYPICALSHOOTER_API UCrosshairWidget : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FPixelCrosshairShape Shape;

	FLinearColor GetColor() const;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SPixelCrosshair> Crosshair;
};
