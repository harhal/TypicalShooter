// Caption over a container's grid (LevelStructures D2, D3): title, detail line and hint in the HUD style; collapsed
// when empty.

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemsContainer/ItemsContainerCaption.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;

class TYPICALSHOOTER_API SContainerCaption : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SContainerCaption) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetCaption(const FItemsContainerCaption& Caption);

private:
	static void SetLine(STextBlock& Line, const FText& Text);

	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> DetailText;
	TSharedPtr<STextBlock> HintText;
};
