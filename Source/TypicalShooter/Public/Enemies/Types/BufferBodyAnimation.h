// Which clip the buffer's body plays (Docs/Features/BufferBody.md R5): idle, flying and its stop by speed, the raised
// tablet while a link holds, and a clip of its own for every reaction. A reaction clip plays to its end even if the
// reaction is over; only a stronger reaction cuts it short. Pure: the body component feeds it on every machine.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/BufferBodyReaction.h"
#include "BufferBodyAnimation.generated.h"

class UAnimSequenceBase;

/** The reactions' clips are the last ones. */
UENUM()
enum class EBufferBodyClip : uint8
{
	Idle,
	Fly,
	FlyStop,
	Link,
	LinkBreak,
	Stagger,
	Death,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FBufferBodyClips
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Idle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Fly;

	/** Once after flying: the chair swings over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> FlyStop;

	/** Looped while the link holds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Link;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> LinkBreak;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Stagger;

	/** Once, holding its last frame (instead of a ragdoll). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Death;

	UAnimSequenceBase* Get(EBufferBodyClip Clip) const;
};

struct TYPICALSHOOTER_API FBufferBodyAnimation
{
	struct FInput
	{
		EBufferBodyReaction Reaction = EBufferBodyReaction::None;
		bool bLinked = false;
		bool bFlying = false;
		/** The clip picked last has played to its end. */
		bool bFinished = false;
	};

	/** The clip for now. */
	EBufferBodyClip Update(const FInput& Input);

	static bool IsLooped(EBufferBodyClip Clip);

private:
	EBufferBodyClip Current = EBufferBodyClip::Idle;
	EBufferBodyReaction LastReaction = EBufferBodyReaction::None;
};
