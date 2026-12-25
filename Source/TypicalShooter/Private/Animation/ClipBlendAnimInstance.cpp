#include "Animation/ClipBlendAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

namespace ClipBlendTracks
{
	void Advance(FClipTrack& Track, const float DeltaSeconds)
	{
		if (!Track.Clip)
		{
			return;
		}
		const float Length = Track.Clip->GetPlayLength();
		Track.Time += DeltaSeconds * Track.Rate;
		if (Track.bLoop && Length > 0.f)
		{
			Track.Time = FMath::Fmod(Track.Time, Length);
			if (Track.Time < 0.f)
			{
				Track.Time += Length;
			}
		}
		else
		{
			Track.Time = FMath::Clamp(Track.Time, 0.f, Length);
		}
	}

	void Extract(const FClipTrack& Track, FPoseContext& Output)
	{
		FAnimationPoseData Data(Output);
		const FAnimExtractContext Context(static_cast<double>(Track.Time), false, FDeltaTimeRecord(), Track.bLoop);
		Track.Clip->GetAnimationPose(Data, Context);
	}
}

void FClipBlend::Play(UAnimSequenceBase* Clip, const bool bLoop, const float Rate, const float InBlendTime)
{
	if (Clip && Clip == Current.Clip && bLoop == Current.bLoop)
	{
		Current.Rate = Rate;
		return;
	}
	Previous = Current.Clip && InBlendTime > 0.f ? Current : FClipTrack();
	Current = FClipTrack();
	Current.Clip = Clip;
	Current.Rate = Rate;
	Current.bLoop = bLoop;
	BlendTime = Previous.Clip ? InBlendTime : 0.f;
	BlendElapsed = 0.f;
}

void FClipBlend::Advance(const float DeltaSeconds)
{
	ClipBlendTracks::Advance(Current, DeltaSeconds);
	ClipBlendTracks::Advance(Previous, DeltaSeconds);
	BlendElapsed += DeltaSeconds;
	if (Previous.Clip && BlendElapsed >= BlendTime - UE_KINDA_SMALL_NUMBER)
	{
		Previous = FClipTrack();
	}
}

float FClipBlend::GetAlpha() const
{
	return !Previous.Clip || BlendTime <= 0.f ? 1.f : FMath::Clamp(BlendElapsed / BlendTime, 0.f, 1.f);
}

bool FClipBlend::IsFinished() const
{
	return Current.Clip && !Current.bLoop && Current.Time >= Current.Clip->GetPlayLength();
}

/** Copies the play state on the game thread, evaluates and blends both poses on the worker thread. */
struct FClipBlendAnimInstanceProxy : public FAnimInstanceProxy
{
	explicit FClipBlendAnimInstanceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	FClipBlend State;
	TArray<FBoneOffset> Offsets;

	virtual void PreUpdate(UAnimInstance* InAnimInstance, const float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
		const UClipBlendAnimInstance* Instance = CastChecked<UClipBlendAnimInstance>(InAnimInstance);
		State = Instance->GetBlend();
		Offsets = Instance->GetBoneOffsets();
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		EvaluateClips(Output);
		BoneOffsets::Apply(Output.Pose, Offsets);
		return true;
	}

private:
	void EvaluateClips(FPoseContext& Output) const
	{
		if (!State.Current.Clip)
		{
			Output.ResetToRefPose();
			return;
		}
		ClipBlendTracks::Extract(State.Current, Output);
		const float Alpha = State.GetAlpha();
		if (State.Previous.Clip && Alpha < 1.f)
		{
			FPoseContext Faded(Output);
			ClipBlendTracks::Extract(State.Previous, Faded);
			FAnimationPoseData CurrentData(Output);
			const FAnimationPoseData FadedData(Faded);
			FAnimationRuntime::BlendTwoPosesTogetherInPlace(CurrentData, FadedData, Alpha);
		}
	}
};

void UClipBlendAnimInstance::PlayClip(UAnimSequenceBase* Clip, const bool bLoop, const float Rate, const float BlendTime)
{
	Blend.Play(Clip, bLoop, Rate, BlendTime);
}

void UClipBlendAnimInstance::PreUpdateAnimation(const float DeltaSeconds)
{
	Blend.Advance(DeltaSeconds); // before the proxy copies the state (Super)
	Super::PreUpdateAnimation(DeltaSeconds);
}

FAnimInstanceProxy* UClipBlendAnimInstance::CreateAnimInstanceProxy()
{
	return new FClipBlendAnimInstanceProxy(this);
}

void UClipBlendAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FClipBlendAnimInstanceProxy*>(InProxy);
}
