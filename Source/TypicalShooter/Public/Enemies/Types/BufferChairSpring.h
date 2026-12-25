// The rocking of the buffer's chair (Docs/Features/BufferBody.md R6): a hit pushes the chair away from the shooter, a damped
// spring brings it back; what hangs on it (head, leg, tail) follows with a softer spring of its own. Pure: the body
// component feeds it on every machine and puts the result on the bones.
// A tilt is where the top of the chair leans, degrees: X forward, Y right of the enemy.

#pragma once

#include "CoreMinimal.h"
#include "BufferChairSpring.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FBufferChairSpringSettings
{
	GENERATED_BODY()

	/** Swings per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0", Units = "Hertz"))
	float Frequency = 0.f;

	/** How fast the swings die out: 0 never, 1 without a single swing back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0", ClampMax = "1"))
	float Damping = 0.f;

	/** Tilting speed one point of damage gives, degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0"))
	float PushPerDamage = 0.f;

	/** The chair never leans further, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0", Units = "Degrees"))
	float MaxTilt = 0.f;

	/** The spring of the head, the leg and the tail; lower than the chair's: they are late. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0", Units = "Hertz"))
	float FollowerFrequency = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocking", meta = (ClampMin = "0", ClampMax = "1"))
	float FollowerDamping = 0.f;
};

struct TYPICALSHOOTER_API FBufferChairSpring
{
	/** A hit flying along Direction (the enemy's space); the steeper it comes, the less it pushes. */
	void Push(const FVector& Direction, float Damage, const FBufferChairSpringSettings& Settings);

	void Step(float DeltaSeconds, const FBufferChairSpringSettings& Settings);

	const FVector2D& GetTilt() const { return Tilt; }

	/** How far the followers are behind the chair. */
	FVector2D GetFollowerLag() const { return Follower - Tilt; }

	/** The rotation, in the enemy's space, that leans something by InTilt. */
	static FQuat ToRotation(const FVector2D& InTilt);

private:
	FVector2D Tilt = FVector2D::ZeroVector;
	FVector2D Speed = FVector2D::ZeroVector;
	FVector2D Follower = FVector2D::ZeroVector;
	FVector2D FollowerSpeed = FVector2D::ZeroVector;
};
