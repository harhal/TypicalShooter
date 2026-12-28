// HUD boss health bar (UMG wrapper, MVP; BossCentaur R27): SBossHealthBar is the view, UBossHealth_Presenter follows the world's
// UBossStatusSubsystem (IBossHealth_Model). The boss is the team's, so the pawn does not matter.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widget/PawnHudWidget.h"
#include "BossHealthWidget.generated.h"

class SBossHealthBar;
class UBossHealth_Presenter;

UCLASS()
class TYPICALSHOOTER_API UBossHealthWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBossHealth_Presenter> Presenter;

	/** A property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SBossHealthBar> Bar;
};
