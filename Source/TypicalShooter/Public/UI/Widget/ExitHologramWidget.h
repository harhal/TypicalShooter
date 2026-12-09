// Pixel hologram over a level exit (LevelGeneration R16): the reward icon in a HUD style frame, tinted by the
// destination biome's colour. Drawn in the world by UExitHologramComponent.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ExitHologramWidget.generated.h"

class SImage;
class SBorder;
class UTexture2D;

UCLASS()
class TYPICALSHOOTER_API UExitHologramWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Icon size on the hologram, widget pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hologram")
	FVector2D IconSize = FVector2D(96.f, 96.f);

	void SetContent(UTexture2D* InIcon, const FLinearColor& InColor);
	UTexture2D* GetIcon() const { return Icon; }
	const FLinearColor& GetColor() const { return Color; }

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void UpdateSlate();

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Icon;

	FLinearColor Color = FLinearColor::White;
	FSlateBrush IconBrush;
	FSlateBrush FrameBrush;
	TSharedPtr<SImage> Image;
	TSharedPtr<SBorder> Frame;
};
