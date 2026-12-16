// Test-only room core with a slot for any trigger and a spawn point (LevelGenerationRules B8).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "ArenaPuzzlesTestSlotCore.generated.h"

/** Test-only core: a slot for any trigger and a spawn point (an arena core needs no spawn tile). */
UCLASS(NotBlueprintable, HideDropdown)
class AArenaPuzzlesTestSlotCore : public AActor
{
	GENERATED_BODY()

public:
	AArenaPuzzlesTestSlotCore()
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		Slot = CreateDefaultSubobject<ULevelSlotComponent>(TEXT("Slot"));
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocation(FVector(100.0, 0.0, 80.0));
		Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button});
		Spawn = CreateDefaultSubobject<ULevelSpawnPointComponent>(TEXT("Spawn"));
		Spawn->SetupAttachment(RootComponent);
		Spawn->SetRelativeLocation(FVector(-150.0, 0.0, 0.0));
	}

	UPROPERTY()
	TObjectPtr<ULevelSlotComponent> Slot;

	UPROPERTY()
	TObjectPtr<ULevelSpawnPointComponent> Spawn;
};
