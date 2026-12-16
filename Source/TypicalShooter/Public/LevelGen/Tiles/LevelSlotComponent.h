// A place for a slot object (a puzzle trigger, lamps, a mechanism) inside a tile, door or core prefab (PuzzleSlots R1,
// BiomeSettings R19): its transform is where the object stands, +X the way it faces (out of the surface it is on).

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelSlotComponent.generated.h"

class UArrowComponent;

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelSlotComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Kinds of slot objects this slot takes (bits of ELevelSlotKind); it holds one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.ELevelSlotKind"))
	int32 Kinds = 0;

	bool Accepts(ELevelSlotKind Kind) const { return (Kinds & (1 << static_cast<int32>(Kind))) != 0; }
	static int32 MakeKinds(std::initializer_list<ELevelSlotKind> List);

protected:
	virtual void OnRegister() override;

private:
#if WITH_EDITORONLY_DATA
	/** Shows the slot in editor viewports. */
	UPROPERTY(Transient)
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
