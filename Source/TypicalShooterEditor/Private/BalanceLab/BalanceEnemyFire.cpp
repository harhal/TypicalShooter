#include "BalanceLab/BalanceEnemyFire.h"

#include "Algo/BinarySearch.h"
#include "BalanceLab/BalanceEnemy.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyLevelSettings.h"

namespace BalanceEnemyFirePrivate
{
	/** An attack without a pause starts again on the next frame. */
	constexpr float MinCycleLength = 1.f / 60.f;
}

FBalanceEnemyFire::FBalanceEnemyFire(const FBalanceEnemy& Enemy, const int32 Count) : Attack(Enemy.Attack), Level(Enemy.Level)
{
	Members.AddDefaulted(FMath::Max(Count, 0));
}

void FBalanceEnemyFire::UpdateTokens()
{
	const UEnemyCoordinationSettings& Settings = *GetDefault<UEnemyCoordinationSettings>();
	TArray<FEnemyTokenCandidate> Candidates;
	for (int32 Id = 0; Id < Members.Num(); ++Id)
	{
		if (Members[Id].DeathTime > Time)
		{
			FEnemyTokenCandidate& Candidate = Candidates.AddDefaulted_GetRef();
			Candidate.Id = Id;
			Candidate.bSeesTarget = true;
		}
	}
	const int32 Bonus = GetDefault<UEnemyLevelSettings>()->GetTokenBonus(Level);
	Tokens.Update(Time, Candidates, Settings.GetTokenCount(Candidates.Num(), Bonus), Settings.TokenRotation);
}

void FBalanceEnemyFire::StartAttacks(FMember& Member, const float End)
{
	Member.ReadyTime = FMath::Max(Member.ReadyTime, Time);
	while (Member.ReadyTime < End)
	{
		for (const float HitTime : Attack.HitTimes)
		{
			PendingHits.Add(Member.ReadyTime + HitTime);
		}
		if (Attack.bOnce)
		{
			Member.DeathTime = Member.ReadyTime + Attack.HitTimes.Last();
			Member.ReadyTime = UE_BIG_NUMBER;
			return;
		}
		Member.ReadyTime += FMath::Max(Attack.Length, BalanceEnemyFirePrivate::MinCycleLength);
	}
}

TArray<float> FBalanceEnemyFire::Advance()
{
	UpdateTokens();
	const float End = Time + FMath::Max(GetDefault<UEnemyCoordinationSettings>()->UpdateInterval, 0.05f);
	for (int32 Id = 0; Id < Members.Num() && !Attack.HitTimes.IsEmpty(); ++Id)
	{
		if (Tokens.HasToken(Id))
		{
			StartAttacks(Members[Id], End);
		}
	}
	PendingHits.Sort();
	const int32 NumDue = Algo::LowerBound(PendingHits, End);
	TArray<float> Hits(PendingHits.GetData(), NumDue);
	PendingHits.RemoveAt(0, NumDue);
	Time = End;
	return Hits;
}
