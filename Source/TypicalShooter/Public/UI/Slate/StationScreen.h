// A lobby station's screen (GameLoop R4, R5, R7): the station's name over a framed panel of lines. Every station is a
// stub for now: the meta shop shows the meta currency and an empty list, the contracts board the main contract, the
// others "COMING SOON". Font and colours from the HUD style; English (the pixel font has no Cyrillic).

#pragma once

#include "CoreMinimal.h"
#include "GameLoop/LobbyStation.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

namespace StationScreenTexts
{
	TYPICALSHOOTER_API FText ComingSoon();
	/** "BENEFITS POINTS: N". */
	TYPICALSHOOTER_API FText Currency(int32 Amount);
	TYPICALSHOOTER_API FText ShopEmpty();
	TYPICALSHOOTER_API FText MainContract();
	TYPICALSHOOTER_API FText Hints();
	/** The lines under the title for a station of Kind; MetaCurrency feeds the meta shop. */
	TYPICALSHOOTER_API TArray<FText> Lines(ELobbyStationKind Kind, int32 MetaCurrency);
}

class TYPICALSHOOTER_API SStationScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SStationScreen) : _Kind(ELobbyStationKind::MetaShop), _MetaCurrency(0) {}
		SLATE_ARGUMENT(FText, Title)
		SLATE_ARGUMENT(ELobbyStationKind, Kind)
		SLATE_ARGUMENT(int32, MetaCurrency)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	const FText& GetTitle() const { return Title; }
	const TArray<FText>& GetLines() const { return Lines; }

private:
	FText Title;
	TArray<FText> Lines;
	FSlateBrush FrameBrush;
};
