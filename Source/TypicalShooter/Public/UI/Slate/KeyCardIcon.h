// Combat HUD key card icon view (IKeyCard_View): the card in a frame while the team has it, else nothing. Look: Combat HUD
// settings, colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/KeyCard_View.h"
#include "Widgets/SCompoundWidget.h"

class TYPICALSHOOTER_API SKeyCardIcon : public SCompoundWidget, public IKeyCard_View
{
public:
	SLATE_BEGIN_ARGS(SKeyCardIcon) : _PanelBrush(nullptr), _IconBrush(nullptr) {}
		/** Owned by the caller (keeps the textures referenced); null = none. */
		SLATE_ARGUMENT(const FSlateBrush*, PanelBrush)
		SLATE_ARGUMENT(const FSlateBrush*, IconBrush)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetHasKeyCard(bool bHasKeyCard) override;
	bool IsShown() const;

private:
	/** Hidden without the card; not this widget itself, whose visibility is its UMG wrapper's. */
	TSharedPtr<SWidget> Content;
};
