// The run's end screen (GameLoop R14, R15): a dark full-screen veil with the outcome in the contract's terms and a
// line saying the players go back to the lobby. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "GameLoop/RunSession.h"
#include "Widgets/SCompoundWidget.h"

namespace RunEndTexts
{
	/** "CONTRACT TERMS AMENDED" / "OVERTIME CLAUSE IN EFFECT"; empty for no outcome. */
	TYPICALSHOOTER_API FText Title(ERunOutcome Outcome);
	TYPICALSHOOTER_API FText Subtitle(ERunOutcome Outcome);
}

class TYPICALSHOOTER_API SRunEndScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRunEndScreen) : _Outcome(ERunOutcome::None) {}
		SLATE_ARGUMENT(ERunOutcome, Outcome)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FText GetTitle() const { return RunEndTexts::Title(Outcome); }
	FText GetSubtitle() const { return RunEndTexts::Subtitle(Outcome); }

private:
	ERunOutcome Outcome = ERunOutcome::None;
};
