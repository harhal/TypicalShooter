#include "Shooting/BurstSchedule.h"

TOptional<float> FBurstSchedule::FireDue(const double Now, const float DeltaSeconds, const float ShotInterval, const float BurstInterval,
	const TFunctionRef<bool()> FireShot)
{
	// Shots are scheduled from the previous one's due time, not from the frame its timer fired in. At most one frame of
	// lateness is carried over: a hitch gives no volley.
	NextShotTime = FMath::Max(NextShotTime, Now - DeltaSeconds);
	// Shots with no interval, and shots already due, go out in the same frame.
	while (ShotsLeft > 0)
	{
		if (!FireShot())
		{
			return {};
		}
		--ShotsLeft;
		if (ShotsLeft > 0 && ShotInterval > 0.f)
		{
			NextShotTime += ShotInterval;
			if (NextShotTime > Now)
			{
				return static_cast<float>(NextShotTime - Now);
			}
		}
	}
	NextShotTime += BurstInterval;
	return static_cast<float>(FMath::Max(NextShotTime - Now, 0.0));
}
