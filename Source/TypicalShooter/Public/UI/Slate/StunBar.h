// A stun bar that stands in a layout (push and stun R20c: under the boss's health). Looks and behaves as the one over an enemy.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Stun_Model.h"
#include "Widgets/SLeafWidget.h"

class TYPICALSHOOTER_API SStunBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SStunBar) {}
		/** Without its frame, slate units. */
		SLATE_ARGUMENT(FVector2D, Size)
		/** Of the server. */
		SLATE_ATTRIBUTE(double, Now)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetStun(const FHudStun& InStun);
	const FHudStun& GetStun() const { return Stun; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** Nothing has built up, no stun, no guard, no glint. */
	bool IsAtRest() const;
	/** Repaints every frame until it is at rest. */
	EActiveTimerReturnType KeepPainting(double, float);

	FVector2D Size = FVector2D::ZeroVector;
	TAttribute<double> Now;
	FHudStun Stun;
	TWeakPtr<FActiveTimerHandle> Painting;
};
