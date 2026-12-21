// The "leave the shift" confirmation (GameLoop R16): a framed panel with the question, the warning that all the loot
// found is lost and the key hints. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

namespace SurrenderTexts
{
	TYPICALSHOOTER_API FText Title();
	/** "ALL LOOT FOUND WILL BE LOST". */
	TYPICALSHOOTER_API FText Warning();
	TYPICALSHOOTER_API FText Hints();
}

class TYPICALSHOOTER_API SSurrenderDialog : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSurrenderDialog) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** The frame's brush, kept alive with the widget. */
	FSlateBrush FrameBrush;
};
