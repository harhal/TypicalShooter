#include "UI/CombatHud/EnemySight.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace EnemySightPrivate
{
	bool IsClear(const AActor& Enemy, const FVector& Eye, const FVector& Point, const AActor* Viewer)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySight), false, Viewer);
		Params.AddIgnoredActor(&Enemy);
		FHitResult Hit;
		while (Enemy.GetWorld()->LineTraceSingleByChannel(Hit, Eye, Point, ECC_Visibility, Params))
		{
			if (!Cast<APawn>(Hit.GetActor()))
			{
				return false;
			}
			// Behind a pawn there may be a wall.
			Params.AddIgnoredActor(Hit.GetActor());
		}
		return true;
	}
}

bool FEnemySight::Sees(const FVector& Eye, const AActor* Viewer, const AActor& Enemy, const double Now, const float Interval)
{
	FAnswer* Known = Answers.Find(&Enemy);
	if (!Known)
	{
		for (auto It = Answers.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		Known = &Answers.Add(&Enemy);
	}
	else if (Now - Known->Time < Interval)
	{
		return Known->bSeen;
	}
	const FVector Middle = Enemy.GetActorLocation();
	const FVector Top = Middle + FVector(0.0, 0.0, Enemy.GetSimpleCollisionHalfHeight());
	*Known = { EnemySightPrivate::IsClear(Enemy, Eye, Top, Viewer) || EnemySightPrivate::IsClear(Enemy, Eye, Middle, Viewer), Now };
	return Known->bSeen;
}
