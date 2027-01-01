#include "UI/Slate/EnemyBarsLayer.h"

#include "GameFramework/Actor.h"
#include "Rendering/DrawElements.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Slate/EnemyBarsShape.h"
#include "UI/Style/HudStyle.h"

void SEnemyBars::Construct(const FArguments& InArgs)
{
	FindPlace = InArgs._FindPlace;
	Now = InArgs._Now;
	IsEnabledByPlayer = InArgs._IsEnabledByPlayer;
}

void SEnemyBars::SetEnemies(const TArray<FHudEnemy>& InEnemies)
{
	Enemies = InEnemies;
	if (!Painting.IsValid())
	{
		Painting = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SEnemyBars::KeepPainting));
	}
}

bool SEnemyBars::IsShown(const FHudEnemy& Enemy) const
{
	return IsEnabledByPlayer.Get(true) && Enemy.Actor.IsValid() && Enemy.Bars.GetOpacity(Now.Get(), UCombatHudSettings::Get().EnemyBars) > 0.f;
}

const FEnemyBars* SEnemyBars::FindShown(const AActor& Actor) const
{
	const FHudEnemy* Found = Enemies.FindByPredicate([this, &Actor](const FHudEnemy& Each) { return Each.Actor == &Actor && IsShown(Each); });
	return Found ? &Found->Bars : nullptr;
}

EActiveTimerReturnType SEnemyBars::KeepPainting(double, float)
{
	Invalidate(EInvalidateWidgetReason::Paint);
	return Enemies.ContainsByPredicate([this](const FHudEnemy& Each) { return IsShown(Each); }) ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

int32 SEnemyBars::OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&, FSlateWindowElementList& OutDrawElements,
	const int32 LayerId, const FWidgetStyle& InWidgetStyle, bool) const
{
	const float Scale = AllottedGeometry.Scale;
	for (const FHudEnemy& Enemy : Enemies)
	{
		const TOptional<FEnemyBarsPlace> Place = Scale > 0.f && IsShown(Enemy) && FindPlace.IsBound() ? FindPlace.Execute(*Enemy.Actor) : TOptional<FEnemyBarsPlace>();
		if (!Place)
		{
			continue;
		}
		for (const FHudPaintRect& Each : EnemyBarsShape::Make(Enemy.Bars, Now.Get(), Place->Position * Scale, Place->Distance, UCombatHudSettings::Get().EnemyBars))
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
				AllottedGeometry.ToPaintGeometry(Each.Rect.GetSize2f() / Scale, FSlateLayoutTransform(Each.Rect.GetTopLeft2f() / Scale)),
				HudStyle::WhiteBrush(), ESlateDrawEffect::None, Each.Color * InWidgetStyle.GetColorAndOpacityTint());
		}
	}
	return LayerId;
}
