// HUD key card icon (UMG wrapper, MVP; BossArena R10): SKeyCardIcon is the view, UKeyCard_Presenter follows the world's
// UKeyCardStatusSubsystem (IKeyCard_Model). The card is the team's, so the pawn does not matter.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widget/PawnHudWidget.h"
#include "KeyCardWidget.generated.h"

class SKeyCardIcon;
class UKeyCard_Presenter;

UCLASS()
class TYPICALSHOOTER_API UKeyCardWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UKeyCard_Presenter> Presenter;

	/** Properties so their textures stay referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	UPROPERTY(Transient)
	FSlateBrush IconBrush;

	TSharedPtr<SKeyCardIcon> Icon;
};
