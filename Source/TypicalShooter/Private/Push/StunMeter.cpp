#include "Push/StunMeter.h"

#include "Push/PushRules.h"

bool FStunMeter::Add(const float Stun, const double Now, const FPushableSettings& Settings, const FPushRules& Rules)
{
	const float Felt = FMath::Max(0.f, Stun) * (1.f - FMath::Clamp(Settings.StunResistance, 0.f, 1.f));
	if (Felt <= 0.f || Settings.StunThreshold <= 0.f || Now < GuardEnd)
	{
		return false;
	}
	Buildup = GetBuildup(Now) + Felt;
	Time = Now;
	FadeSpeed = Rules.StunFadeTime > 0.f ? Settings.StunThreshold / Rules.StunFadeTime : 0.f;
	if (Buildup < Settings.StunThreshold)
	{
		return false;
	}
	Start(Now, Settings, Rules);
	return true;
}

void FStunMeter::Start(const double Now, const FPushableSettings& Settings, const FPushRules& Rules)
{
	Buildup = 0.f;
	StunEnd = Now + Settings.StunDuration;
	GuardEnd = StunEnd + Rules.StunGuardTime;
}

float FStunMeter::GetBuildup(const double Now) const
{
	return FMath::Max(0.f, Buildup - FadeSpeed * static_cast<float>(Now - Time));
}
