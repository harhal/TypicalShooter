// Part of the item panel under the description: outputs, traits, numbers with their parts, what is given under conditions (ItemUpgrades R39).

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemInfo/ItemInfoDisplay.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

class TYPICALSHOOTER_API SItemInfoLines : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemInfoLines) {}
		/** Without the parts of the numbers. */
		SLATE_ATTRIBUTE(bool, Compact)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetDisplay(const FItemInfoDisplay& Display);

private:
	/** One line: what the outputs take, in the colours of their marks. */
	void AddPorts(const TArray<FItemInfoTag>& Ports);
	/** The value at the right edge. */
	void AddNumber(const FText& Name, const FText& Value);
	void AddText(const FText& Text, const FLinearColor& Color, const TAttribute<EVisibility>& InVisibility = EVisibility::HitTestInvisible);
	void AddGap();

	TSharedPtr<SVerticalBox> Lines;
	TAttribute<EVisibility> PartsVisibility;
};
