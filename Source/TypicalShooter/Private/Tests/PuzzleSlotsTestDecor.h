// Test-only decor prefab with one trigger slot taking every trigger kind (PuzzleSlots R3, R7).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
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

namespace PuzzleSlotsTestDecor
{
	/**
	 * Gives every arena of Biome one decor per cell with a slot for any trigger (puzzles need slots, LevelGenerationRules
	 * B8): Style (made if null) gets the decor set and goes on the big and small arenas.
	 */
	inline ULevelArenaStyle* AddSlotDecor(ULevelBiome& Biome, ULevelArenaStyle* Style = nullptr)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>(&Biome);
		ULevelTile* Tile = NewObject<ULevelTile>(Set);
		Tile->Role = ELevelTileRole::Decor;
		Tile->Prefab = APuzzleSlotsTestDecor::StaticClass();
		Set->Tiles.Add(Tile);
		Style = Style ? Style : NewObject<ULevelArenaStyle>(&Biome);
		Style->TileSet = Set;
		Style->MinDecorPerCell = Style->MaxDecorPerCell = 1;
		Biome.Rooms.BigArenaStyles = Biome.Rooms.SmallArenaStyles = {{Style, 1.f}};
		return Style;
	}
}
