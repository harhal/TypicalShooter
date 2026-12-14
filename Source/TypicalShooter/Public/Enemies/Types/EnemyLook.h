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
	FVector Size = FVector(10.f);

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

	/** Is Point (relative to the capsule centre) within this part, grown by Margin? Parts are boxes for this. */
	bool Contains(const FVector& Point, float Margin = 0.f) const;
};

USTRUCT(BlueprintType)
struct FEnemyLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Body = FLinearColor(0.16f, 0.05f, 0.08f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Accent = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FEnemyLookPart> Parts;
};

/** The looks of the enemy types; groups used by the types' state. */
namespace EnemyLooks
{
	TYPICALSHOOTER_API extern const FName WingsFolded;
	TYPICALSHOOTER_API extern const FName WingsOpen;
	TYPICALSHOOTER_API extern const FName Tank;

	/** BP_Enemy brings its own body mesh: only accent lights (visor, shoulders). */
	TYPICALSHOOTER_API FEnemyLook Shooter();
	/** A skinned dog mesh (AEnemyCyberDog): only accent lights on its bones (visor, collar, back implant). */
	TYPICALSHOOTER_API FEnemyLook CyberDog();
	TYPICALSHOOTER_API FEnemyLook ImpDrone();
	TYPICALSHOOTER_API FEnemyLook Caster();
	TYPICALSHOOTER_API FEnemyLook Hacker();
	TYPICALSHOOTER_API FEnemyLook Buffer();
	TYPICALSHOOTER_API FEnemyLook Summoner();

	/** Hue of a colour, degrees 0-360. */
	TYPICALSHOOTER_API float Hue(const FLinearColor& Color);

	/** Shortest distance between two hues, degrees 0-180. */
	TYPICALSHOOTER_API float HueDistance(float A, float B);
}
