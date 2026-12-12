// A place for an arena puzzle trigger inside a tile prefab (PuzzleSlots R1): its transform is where the trigger stands,
// +X the way it faces (out of the surface it is on).

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelTriggerSlotComponent.generated.h"

class UArrowComponent;

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelTriggerSlotComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Trigger kinds this slot takes (bits of EArenaTriggerKind; Mechanism is ignored). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Slot", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.EArenaTriggerKind"))
	int32 Kinds = 0;

	bool Accepts(EArenaTriggerKind Kind) const { return (Kinds & (1 << static_cast<int32>(Kind))) != 0; }
	static int32 MakeKinds(std::initializer_list<EArenaTriggerKind> List);

protected:
	virtual void OnRegister() override;

private:
#if WITH_EDITORONLY_DATA
	/** Shows the slot in editor viewports. */
	UPROPERTY(Transient)
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
