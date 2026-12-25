#include "Enemies/Types/BufferBodyAnimation.h"

namespace
{
	EBufferBodyClip GetReactionClip(const EBufferBodyReaction Reaction)
	{
		switch (Reaction)
		{
		case EBufferBodyReaction::LinkBreak: return EBufferBodyClip::LinkBreak;
		case EBufferBodyReaction::Stagger: return EBufferBodyClip::Stagger;
		case EBufferBodyReaction::Death: return EBufferBodyClip::Death;
		default: return EBufferBodyClip::Idle;
		}
	}
}

UAnimSequenceBase* FBufferBodyClips::Get(const EBufferBodyClip Clip) const
{
	switch (Clip)
	{
	case EBufferBodyClip::Fly: return Fly;
	case EBufferBodyClip::FlyStop: return FlyStop;
	case EBufferBodyClip::Link: return Link;
	case EBufferBodyClip::LinkBreak: return LinkBreak;
	case EBufferBodyClip::Stagger: return Stagger;
	case EBufferBodyClip::Death: return Death;
	default: return Idle;
	}
}

EBufferBodyClip FBufferBodyAnimation::Update(const FInput& Input)
{
	const bool bStronger = Input.Reaction > LastReaction;
	LastReaction = Input.Reaction;
	if (bStronger)
	{
		Current = GetReactionClip(Input.Reaction);
		return Current;
	}
	const bool bReacting = Current >= EBufferBodyClip::LinkBreak;
	if (Current == EBufferBodyClip::Death || (bReacting && !Input.bFinished))
	{
		return Current;
	}
	const bool bStopping = Current == EBufferBodyClip::Fly || (Current == EBufferBodyClip::FlyStop && !Input.bFinished);
	Current = Input.bFlying ? EBufferBodyClip::Fly
		: bStopping ? EBufferBodyClip::FlyStop
		: Input.bLinked ? EBufferBodyClip::Link
		: EBufferBodyClip::Idle;
	return Current;
}

bool FBufferBodyAnimation::IsLooped(const EBufferBodyClip Clip)
{
	return Clip == EBufferBodyClip::Idle || Clip == EBufferBodyClip::Fly || Clip == EBufferBodyClip::Link;
}
