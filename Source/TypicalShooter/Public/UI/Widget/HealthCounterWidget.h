// HUD health counter: the owning player's health, read every frame from the pawn's ASC
// (text from HealthDisplay::GetHealthText; font and colour from the HUD style, danger colour when low).

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "UI/Style/HudStyleSettings.h"
#include "HealthCounterWidget.generated.h"

class STextBlock;
class UAbilitySystemComponent;

UCLASS()
class TYPICALSHOOTER_API UHealthCounterWidget : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Counter;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	const UAbilitySystemComponent* GetPawnAsc() const;
	FText GetText() const;
	FSlateColor GetColor() const;

	TSharedPtr<STextBlock> Text;
};
