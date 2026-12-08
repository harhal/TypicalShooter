// Visual theme of level pieces (Run R15, R16): materials per piece kind and colours handed to the pieces' materials as
// parameters. A biome has one for its whole level; an arena style has a partial one blended over the biome's in its arena.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "Materials/MaterialInterface.h"
#include "LevelVisualTheme.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelVisualTheme
{
	GENERATED_BODY()

	/** Material names the colours are handed to (vector parameters). */
	static const FName BaseParameter;
	static const FName AccentParameter;
	static const FName EmissiveParameter;

	/** Replaces every material of the pieces of a kind; none = the prefab's own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> FloorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> WallMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> DoorwayMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> RampMaterial;

	/** Corridor floor stripes (LevelRooms R22). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> StripeMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bBaseColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bBaseColor"))
	FLinearColor BaseColor = FLinearColor::Gray;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bAccentColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bAccentColor"))
	FLinearColor AccentColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bEmissiveColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bEmissiveColor"))
	FLinearColor EmissiveColor = FLinearColor::Black;

	/** Biome: tint of the level's directional light; arena style: colour of the arena's own light (Run R17). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bLightTint = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bLightTint"))
	FLinearColor LightTint = FLinearColor::White;

	const TSoftObjectPtr<UMaterialInterface>& GetMaterial(ELevelRoomPieceKind Kind) const;

	/** Some colour is set: the pieces need dynamic material instances. */
	bool HasColors() const { return bBaseColor || bAccentColor || bEmissiveColor; }
};

namespace LevelVisualTheme
{
	/**
	 * Style over Base: a material the style sets replaces Base's; a colour only one sets is taken from it; a colour both
	 * set is Base's blended towards the style's by StyleWeight (0-1, in HSV).
	 */
	TYPICALSHOOTER_API FLevelVisualTheme Blend(const FLevelVisualTheme& Base, const FLevelVisualTheme& Style, float StyleWeight);
}
