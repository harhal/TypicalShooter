// Grey box look of an enemy type (enemy tactics R20): a few primitive parts around the capsule centre - dark body parts
// and glowing accent parts in the type's own colour. A type tells itself apart by silhouette and accent colour; its weak
// spots sit inside its parts, so the player sees where to aim. Parts may belong to a group that the type shows / hides
// or lights up by its state (the imp drone's wings and tank).

#pragma once

#include "CoreMinimal.h"
#include "EnemyLook.generated.h"

UENUM(BlueprintType)
enum class EEnemyLookShape : uint8
{
	Cube,
	Cylinder,
	Sphere,
	Cone,
};

USTRUCT(BlueprintType)
struct FEnemyLookPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	EEnemyLookShape Shape = EEnemyLookShape::Cube;

	/** Centre, relative to the capsule centre (X forward), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (Units = "cm"))
	FVector Location = FVector::ZeroVector;

	/** Full size along the part's own axes before Rotation, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (Units = "cm"))
	FVector Size = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FRotator Rotation = FRotator::ZeroRotator;

	/** In the accent colour (else the body colour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	bool bAccent = false;

	/** Emissive strength (0 = no glow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float Glow = 0.f;

	/** The type shows / hides or lights up its parts by group (none = always shown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FName Group;

	/** Follows this bone of the owner's body mesh (none = fixed to the capsule). Location / Rotation stay relative to the
	 *  capsule centre, as they are in the mesh's reference pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FName Bone;

	/** Follows this component of the owner, e.g. a body part (none = fixed to the capsule). Location / Rotation stay relative to
	 *  the capsule centre, with that component where the blueprint puts it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FName Parent;

	/** Is Point (relative to the capsule centre) within this part, grown by Margin? Parts are boxes for this. */
	bool Contains(const FVector& Point, float Margin = 0.f) const;
};

USTRUCT(BlueprintType)
struct FEnemyLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Body = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Accent = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FEnemyLookPart> Parts;
};

namespace EnemyLooks
{
	/** Hue of a colour, degrees 0-360. */
	TYPICALSHOOTER_API float Hue(const FLinearColor& Color);

	/** Shortest distance between two hues, degrees 0-180. */
	TYPICALSHOOTER_API float HueDistance(float A, float B);
}
