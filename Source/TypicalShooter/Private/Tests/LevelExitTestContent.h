// The grey exit and its parts for tests: the sign and holograms are components of its blueprint (NoConstantsInCode R7h).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Components/TextRenderComponent.h"
#include "LevelGen/ExitHologramComponent.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "TileTestContent.h"

namespace LevelExitTest
{
	inline ALevelExit* Spawn(UWorld& World, const FLevelParams& Params = FLevelParams(), const FTransform& At = FTransform::Identity)
	{
		return TileTestContent::SpawnTile<ALevelExit>(World, ELevelTileRole::Exit, At, [&Params](ALevelExit& Exit) { Exit.SetNextParams(Params); });
	}

	template <typename T>
	T* GetPart(const AActor& Actor, const FName Name)
	{
		TInlineComponentArray<T*> Parts(&Actor);
		T** Found = Parts.FindByPredicate([Name](const T* Part) { return Part->GetFName() == Name; });
		return Found ? *Found : nullptr;
	}

	inline const UTextRenderComponent* GetSign(const ALevelExit& Exit) { return Exit.FindComponentByClass<UTextRenderComponent>(); }
	inline FString GetSignText(const ALevelExit& Exit) { return GetSign(Exit)->Text.ToString(); }
	inline const UExitHologramComponent* GetHologram(const ALevelExit& Exit) { return GetPart<UExitHologramComponent>(Exit, TEXT("Hologram")); }
	inline const UExitHologramComponent* GetBiomeIcon(const ALevelExit& Exit) { return GetPart<UExitHologramComponent>(Exit, TEXT("BiomeIcon")); }

	inline const UStateIndicatorComponent* GetLamps(const ALevelExit& Exit)
	{
		const TArray<UStateIndicatorComponent*> Rows = LevelObjectLamps::GetStateRows(Exit);
		return Rows.IsEmpty() ? nullptr : Rows[0];
	}

	inline double GetDoorTop(const ALevelExit& Exit) { return TileTestContent::GetBody(Exit)->Bounds.GetBox().Max.Z - Exit.GetActorLocation().Z; }
}

#endif
