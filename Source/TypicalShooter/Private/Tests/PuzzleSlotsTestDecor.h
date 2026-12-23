// Test-only decor prefab with one trigger slot taking every trigger kind (PuzzleSlots R3, R7).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelBiomeTestFixture.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "PuzzleSlotsTestDecor.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class APuzzleSlotsTestDecor : public AActor
{
	GENERATED_BODY()

public:
	APuzzleSlotsTestDecor()
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		Slot = CreateDefaultSubobject<ULevelSlotComponent>(TEXT("Slot"));
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocation(FVector(-30.0, 0.0, 80.0));
		Slot->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
		Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button,
			ELevelSlotKind::Mechanism});
	}

	UPROPERTY()
	TObjectPtr<ULevelSlotComponent> Slot;
};

#if WITH_DEV_AUTOMATION_TESTS

namespace PuzzleSlotsTestDecor
{
	/**
	 * Gives every arena of Biome a slot-bearing floor tile (puzzles need slots, LevelGenerationRules
	 * B8): Style (made if null, keeping the arenas' encounter) gets the base tiles plus this tile and goes on the big and
	 * small arenas.
	 */
	inline ULevelArenaStyle* AddSlotDecor(ULevelBiome& Biome, ULevelArenaStyle* Style = nullptr)
	{
		const ULevelArenaStyle* Old = Biome.Rooms.SmallArenaStyles.IsEmpty() ? nullptr : Biome.Rooms.SmallArenaStyles[0].Style.Get();
		const TSoftClassPtr<AActor> SlotTile(APuzzleSlotsTestDecor::StaticClass());
		const ULevelTileSet* Set = LevelBiomeTest::MakeSet({}, {LevelBiomeTest::MakeTile(ELevelTileRole::Floor, SlotTile)});
		if (!Style)
		{
			Style = LevelParamsTest::MakeStyle<ULevelArenaStyle>(&Biome);
			Style->Encounter = Old ? Old->Encounter : nullptr;
		}
		Style->TileSet = Set;
		Biome.Rooms.BigArenaStyles = Biome.Rooms.SmallArenaStyles = {{Style, 1.f}};
		return Style;
	}
}

#endif
