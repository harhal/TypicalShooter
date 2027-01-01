// HUD bars over the enemies (UMG wrapper, MVP; push and stun R19): SEnemyBars is the view, UEnemyBars_Presenter follows the world's
// UEnemyBarsSubsystem (IEnemyBars_Model). Has to cover the whole screen: it finds where the owning player sees an enemy.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/EnemySight.h"
#include "UI/Widget/PawnHudWidget.h"
#include "EnemyBarsWidget.generated.h"

class SEnemyBars;
class UEnemyBars_Presenter;
struct FEnemyBarsPlace;

UCLASS()
class TYPICALSHOOTER_API UEnemyBarsWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TOptional<FEnemyBarsPlace> FindPlace(const AActor& Enemy);
	double GetNow() const;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyBars_Presenter> Presenter;

	TSharedPtr<SEnemyBars> Bars;
	FEnemySight Sight;
};
