// World space widget over a level exit showing UExitHologramWidget (LevelGeneration R16): the next level's reward
// icon in the destination biome's colour; hidden without an icon (and no widget is made until the first icon). Pure
// presentation, set on every machine.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "ExitHologramComponent.generated.h"

class UTexture2D;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UExitHologramComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UExitHologramComponent();

	/** Shows Icon tinted by Color; no icon hides the hologram. */
	UFUNCTION(BlueprintCallable, Category = "Hologram")
	void SetContent(UTexture2D* InIcon, const FLinearColor& InColor);
	UTexture2D* GetIcon() const { return Icon; }
	const FLinearColor& GetColor() const { return Color; }

	virtual void InitWidget() override;

private:
	void PushContent() const;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Icon;

	FLinearColor Color = FLinearColor::White;
};
