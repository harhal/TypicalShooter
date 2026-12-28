// A page of a comic over the whole screen (ChapterEnding R9): picture, text, page number, hints. A plain view: the
// component that shows it says what to draw. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class SImage;
class STextBlock;
class UTexture2D;

class TYPICALSHOOTER_API SComicScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SComicScreen) {}
		SLATE_ARGUMENT(FVector2D, PageSize)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Without an Image the page is plain grey. The caller keeps Image alive. */
	void ShowPage(UTexture2D* Image, const FText& Text, const FText& PageNumber, const FText& Hints);

	FText GetText() const;
	FText GetPageNumber() const;
	FText GetHints() const;

private:
	FSlateBrush PageBrush;
	TSharedPtr<SImage> PageImage;
	TSharedPtr<STextBlock> TextBlock;
	TSharedPtr<STextBlock> PageNumberBlock;
	TSharedPtr<STextBlock> HintsBlock;
};
