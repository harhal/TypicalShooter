// Test-only decor prefab with one trigger slot taking every trigger kind (PuzzleSlots R3, R7).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"
#include "PuzzleSlotsTestDecor.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class APuzzleSlotsTestDecor : public AActor
{
	GENERATED_BODY()

public:
	APuzzleSlotsTestDecor()
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		Slot = CreateDefaultSubobject<ULevelTriggerSlotComponent>(TEXT("Slot"));
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocation(FVector(-30.0, 0.0, 80.0));
		Slot->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
		Slot->Kinds = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Target, EArenaTriggerKind::Destructible, EArenaTriggerKind::Button});
	}

	UPROPERTY()
	TObjectPtr<ULevelTriggerSlotComponent> Slot;
};
