#include "UI/Slate/StunBar.h"

#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Slate/EnemyBarsShape.h"
#include "UI/Slate/HudPaint.h"

void SStunBar::Construct(const FArguments& InArgs)
{
	Size = InArgs._Size;
	Now = InArgs._Now;
}

void SStunBar::SetStun(const FHudStun& InStun)
{
	Stun = InStun;
	if (!Painting.IsValid())
	{
		Painting = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SStunBar::KeepPainting));
	}
}

FVector2D SStunBar::ComputeDesiredSize(float) const
{
	return Size + FVector2D(2.0 * UCombatHudSettings::Get().EnemyBars.Frame);
}

bool SStunBar::IsAtRest() const
{
	const double At = Now.Get();
	return At >= Stun.GuardEnd && At >= Stun.StunEnd && Stun.GetBuildup(At) <= 0.f && !Stun.IsGlinting(At, UCombatHudSettings::Get().EnemyBars);
}

EActiveTimerReturnType SStunBar::KeepPainting(double, float)
{
	Invalidate(EInvalidateWidgetReason::Paint);
	return IsAtRest() ? EActiveTimerReturnType::Stop : EActiveTimerReturnType::Continue;
}

int32 SStunBar::OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&, FSlateWindowElementList& OutDrawElements,
	const int32 LayerId, const FWidgetStyle& InWidgetStyle, bool) const
{
	const FEnemyBarsLook& Look = UCombatHudSettings::Get().EnemyBars;
	const float Scale = AllottedGeometry.Scale;
	const FVector2D Inside = Size * Scale;
	if (Inside.GetMin() > 0.0)
	{
		HudPaint::AddRects(EnemyBarsShape::MakeStun(Stun, Now.Get(), FIntPoint(Look.Frame, Look.Frame), FIntPoint(FMath::RoundToInt32(Inside.X), FMath::RoundToInt32(Inside.Y)), 1.f, Look),
			AllottedGeometry, OutDrawElements, LayerId, InWidgetStyle);
	}
	return LayerId;
}
