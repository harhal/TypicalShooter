#include "Push/PushMeter.h"

#include "Push/PushRules.h"

FPushAnswer FPushMeter::Add(const float Strength, const double Now, const FPushableSettings& Settings, const FPushRules& Rules)
{
	Pushes.RemoveAll([Now](const FPush& Push) { return Now >= Push.Start + Push.Duration; });
	FPushAnswer Answer;
	const float Felt = FMath::Max(0.f, Strength) * (1.f - FMath::Clamp(Settings.PushResistance, 0.f, 1.f));
	if (Felt <= 0.f)
	{
		return Answer;
	}
	Answer.Accepted = FMath::Min(Felt, FMath::Max(0.f, Settings.PushLimit - GetSpeed(Now)));
	Answer.ToStun = (Felt - Answer.Accepted) * Rules.ExcessToStun;
	if (Answer.Accepted > 0.f)
	{
		Pushes.Add({Answer.Accepted, Now, Rules.PushDuration});
	}
	return Answer;
}

float FPushMeter::GetSpeed(const double Now) const
{
	float Speed = 0.f;
	for (const FPush& Push : Pushes)
	{
		const float Passed = static_cast<float>(Now - Push.Start);
		Speed += Passed < Push.Duration ? Push.Speed * (1.f - Passed / Push.Duration) : 0.f;
	}
	return Speed;
}
