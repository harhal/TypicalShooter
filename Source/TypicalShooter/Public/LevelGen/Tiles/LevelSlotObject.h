// What stands in a tile's slots (BiomeSettings R18): puzzle triggers, mechanisms, shop offers, recycling stations. Not a tile: it has no
// place of its own in a room, it takes a slot (ULevelSlotComponent) of its kind. A style's set holds them in a list of their own.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelSlotObject.generated.h"

class ULevelTileSet;
enum class EArenaTriggerKind : uint8;
struct FLevelRoomGeometry;
struct FLevelTileIssue;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelSlotObject : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The slots it stands in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot Object")
	ELevelSlotKind Kind = ELevelSlotKind::Target;

	/** Of the kind's actor class (LevelSlotObjects::GetPrefabClass). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot Object")
	TSoftClassPtr<AActor> Prefab;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

/** A slot object candidate and its relative chance among those of its kind. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelSlotObjectEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot Object", meta = (AssetBundles = "Client,Server"))
	TObjectPtr<const ULevelSlotObject> Object;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot Object", meta = (ClampMin = 0))
	float Weight = 1.f;
};

namespace LevelSlotObjects
{
	TYPICALSHOOTER_API FString GetKindName(ELevelSlotKind Kind);

	/** The slots a puzzle trigger stands in. */
	TYPICALSHOOTER_API ELevelSlotKind FromTrigger(EArenaTriggerKind Kind);

	/** The native class an object of Kind must be: the actor the builder drives. */
	TYPICALSHOOTER_API UClass* GetPrefabClass(ELevelSlotKind Kind);

	/** Set has a usable object of Kind (an object, weight > 0) supporting States. */
	TYPICALSHOOTER_API bool HasObject(const ULevelTileSet& Set, ELevelSlotKind Kind, int32 States = 0);

	/** One of Set's objects of Kind supporting States (bits of ETileState, 0 = any) by weight, from Seed (same seed, same object); nullptr if it has none. */
	TYPICALSHOOTER_API const ULevelSlotObject* Pick(const ULevelTileSet& Set, ELevelSlotKind Kind, int32 Seed, int32 States = 0);
	/** One of Set's objects Fits says yes to, by weight, from Seed. */
	TYPICALSHOOTER_API const ULevelSlotObject* PickFitting(const ULevelTileSet& Set, int32 Seed, TFunctionRef<bool(const ULevelSlotObject&)> Fits);

	/** Errors: no prefab, another actor's prefab, geometry too big for its slot. Measured in World. */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckInWorld(UWorld& World, const ULevelSlotObject& Object, const FLevelRoomGeometry& Geometry);
}
