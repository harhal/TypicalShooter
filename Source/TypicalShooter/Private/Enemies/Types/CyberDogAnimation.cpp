#include "Enemies/Types/CyberDogAnimation.h"

#include "Animation/AnimSequenceBase.h"

UAnimSequenceBase* FCyberDogClips::Get(const ECyberDogClip Clip) const
{
	switch (Clip)
	{
	case ECyberDogClip::Walk: return Walk;
	case ECyberDogClip::Run: return Run;
	case ECyberDogClip::WindUp: return WindUp;
	case ECyberDogClip::Lunge: return Lunge;
	case ECyberDogClip::Recover: return Recover;
	case ECyberDogClip::Death: return Death;
	default: return Idle;
	}
}

namespace CyberDogAnimation
{
	namespace
	{
		FPick Looped(const ECyberDogClip Clip, const float Rate = 1.f)
		{
			FPick Result;
			Result.Clip = Clip;
			Result.Rate = Rate;
			return Result;
		}

		FPick Fitted(const ECyberDogClip Clip)
		{
			FPick Result;
			Result.Clip = Clip;
			Result.bLoop = false;
			Result.bFitToState = true;
			return Result;
		}
	}

	FPick Pick(const EEnemyMeleeState State, const float GroundSpeed, const FCyberDogAnimTuning& Tuning, const bool bDead)
	{
		if (bDead)
		{
			FPick Death;
			Death.Clip = ECyberDogClip::Death;
			Death.bLoop = false;
			return Death;
		}
		switch (State)
		{
		case EEnemyMeleeState::WindUp: return Fitted(ECyberDogClip::WindUp);
		case EEnemyMeleeState::Lunge: return Looped(ECyberDogClip::Lunge);
		case EEnemyMeleeState::Recover: return Fitted(ECyberDogClip::Recover);
		default: break;
		}
		if (GroundSpeed < Tuning.IdleSpeed)
		{
			return Looped(ECyberDogClip::Idle);
		}
		const bool bRun = GroundSpeed >= Tuning.RunSpeed;
		const float ClipSpeed = FMath::Max(bRun ? Tuning.RunClipSpeed : Tuning.WalkClipSpeed, 1.f);
		return Looped(bRun ? ECyberDogClip::Run : ECyberDogClip::Walk, FMath::Clamp(GroundSpeed / ClipSpeed, Tuning.MinRate, Tuning.MaxRate));
	}
}
