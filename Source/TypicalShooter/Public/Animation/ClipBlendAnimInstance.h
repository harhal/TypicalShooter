// Native anim instance that plays one clip at a time and crossfades to the next one (no anim graph): a body whose owner
// simply picks "the clip for now" every frame - the cyber dog (Docs/Features/EnemyTactics.md). The game thread keeps the
// play state (FClipBlend); the proxy copies it and blends the two poses on the worker thread.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/BoneOffsets.h"
#include "ClipBlendAnimInstance.generated.h"

class UAnimSequenceBase;

USTRUCT()
struct FClipTrack
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> Clip;

	/** Seconds into the clip. */
	float Time = 0.f;
	float Rate = 1.f;
	bool bLoop = true;
};

/** What plays: the current clip fading in over the previous one. */
USTRUCT()
struct TYPICALSHOOTER_API FClipBlend
{
	GENERATED_BODY()

	UPROPERTY()
	FClipTrack Current;

	/** Fading out; dropped once the fade is over. */
	UPROPERTY()
	FClipTrack Previous;

	float BlendTime = 0.f;
	float BlendElapsed = 0.f;

	/**
	 * Clip from its beginning, fading over BlendTime from what played. The clip already playing with the same loop flag goes
	 * on (only its rate changes); null stops everything.
	 */
	void Play(UAnimSequenceBase* Clip, bool bLoop, float Rate, float InBlendTime);

	/** Moves both clips on (a loop wraps, a one-shot holds its last frame) and the fade. */
	void Advance(float DeltaSeconds);

	/** Weight of the current clip, 0-1. */
	float GetAlpha() const;

	/** A one-shot reached its end. */
	bool IsFinished() const;
};

UCLASS(Transient, NotBlueprintable)
class TYPICALSHOOTER_API UClipBlendAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** See FClipBlend::Play. */
	void PlayClip(UAnimSequenceBase* Clip, bool bLoop, float Rate, float BlendTime);

	/** Bones turned on top of the clips from now on (BoneOffsets::Apply); empty = none. */
	void SetBoneOffsets(TArray<FBoneOffset> Offsets) { BoneOffsets = MoveTemp(Offsets); }

	const FClipBlend& GetBlend() const { return Blend; }
	const TArray<FBoneOffset>& GetBoneOffsets() const { return BoneOffsets; }

protected:
	virtual void PreUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	UPROPERTY(Transient)
	FClipBlend Blend;

	TArray<FBoneOffset> BoneOffsets;
};
