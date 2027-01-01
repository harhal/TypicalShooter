// Combat HUD bars over the enemies (IEnemyBars_View): covers the whole screen and paints them where the enemies are seen. The
// place follows the camera every frame, everything else comes from the presenter. Look: Combat HUD settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/EnemyBars_Model.h"
#include "UI/CombatHud/EnemyBars_View.h"
#include "Widgets/SLeafWidget.h"

/** Where the bars of an enemy stand now. */
struct FEnemyBarsPlace
{
	/** The middle of their lower edge, units of the view. */
	FVector2D Position = FVector2D::ZeroVector;
	/** From the camera, cm. */
	float Distance = 0.f;
};

/** Unset for an enemy that is not seen. */
DECLARE_DELEGATE_RetVal_OneParam(TOptional<FEnemyBarsPlace>, FFindEnemyBarsPlace, const AActor&);

class TYPICALSHOOTER_API SEnemyBars : public SLeafWidget, public IEnemyBars_View
{
public:
	SLATE_BEGIN_ARGS(SEnemyBars) {}
		SLATE_EVENT(FFindEnemyBarsPlace, FindPlace)
		/** Of the server. */
		SLATE_ATTRIBUTE(double, Now)
		SLATE_ATTRIBUTE(bool, IsEnabledByPlayer)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetEnemies(const TArray<FHudEnemy>& InEnemies) override;

	/** The bars shown over Actor now; null if there are none. */
	const FEnemyBars* FindShown(const AActor& Actor) const;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	bool IsShown(const FHudEnemy& Enemy) const;
	/** Repaints every frame while any bars are shown. */
	EActiveTimerReturnType KeepPainting(double, float);

	FFindEnemyBarsPlace FindPlace;
	TAttribute<double> Now;
	TAttribute<bool> IsEnabledByPlayer;
	TArray<FHudEnemy> Enemies;
	TWeakPtr<FActiveTimerHandle> Painting;
};
