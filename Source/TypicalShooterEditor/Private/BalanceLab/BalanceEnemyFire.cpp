#include "BalanceLab/BalanceEnemyFire.h"

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyLevelSettings.h"

FBalanceEnemyFire::FBalanceEnemyFire(const TConstArrayView<FBalanceEnemy> InEnemies, const float StartTime)
	: Enemies(InEnemies)
	, NextUpdate(StartTime)
{
	Members.AddDefaulted(Enemies.Num());
	for (int32 Id = 0; Id < Members.Num(); ++Id)
	{
		// One that deals no damage itself never attacks.
		Members[Id].ReadyTime = Enemies[Id].Attack.HitTimes.IsEmpty() ? UE_BIG_NUMBER : StartTime;
	}
}

TOptional<FBalanceHit> FBalanceEnemyFire::Step(const float Until)
{
	while (true)
	{
		const int32 HitIndex = FindNextHit();
		const int32 Attacker = FindNextAttacker();
		const float HitTime = HitIndex != INDEX_NONE ? PendingHits[HitIndex].Hit.Time : UE_BIG_NUMBER;
		const float AttackTime = Attacker != INDEX_NONE ? Members[Attacker].ReadyTime : UE_BIG_NUMBER;
		if (FMath::Min3(NextUpdate, AttackTime, HitTime) >= Until)
		{
			return {};
		}
		if (NextUpdate <= FMath::Min(AttackTime, HitTime))
		{
			UpdateTokens(NextUpdate);
			NextUpdate += FMath::Max(GetDefault<UEnemyCoordinationSettings>()->UpdateInterval, UBalanceLabSettings::Get().MinInterval);
		}
		else if (AttackTime <= HitTime)
		{
			StartAttack(Attacker);
		}
		else
		{
			const FPendingHit Pending = PendingHits[HitIndex];
			PendingHits.RemoveAtSwap(HitIndex);
			if (Enemies[Pending.Member].Attack.bOnce)
			{
				Kill(Pending.Member, Pending.Hit.Time);
			}
			return Pending.Hit;
		}
	}
}

void FBalanceEnemyFire::Kill(const int32 Id, const float Time)
{
	if (!Members[Id].bAlive)
	{
		return;
	}
	Members[Id].bAlive = false;
	PendingHits.RemoveAll([Id, Time](const FPendingHit& Pending) { return Pending.Member == Id && Pending.CommitTime > Time; });
	// The group is recomputed at once when one of it dies (enemy coordination).
	UpdateTokens(Time);
}

void FBalanceEnemyFire::UpdateTokens(const float Time)
{
	const UEnemyCoordinationSettings& Settings = *GetDefault<UEnemyCoordinationSettings>();
	TArray<FEnemyTokenCandidate> Alive;
	int32 GroupLevel = 1;
	for (int32 Id = 0; Id < Members.Num(); ++Id)
	{
		if (Members[Id].bAlive)
		{
			FEnemyTokenCandidate& Candidate = Alive.AddDefaulted_GetRef();
			Candidate.Id = Id;
			Candidate.bSeesTarget = !Enemies[Id].Attack.HitTimes.IsEmpty();
			GroupLevel = FMath::Max(GroupLevel, Enemies[Id].Level);
		}
	}
	const int32 Bonus = GetDefault<UEnemyLevelSettings>()->GetTokenBonus(GroupLevel);
	Tokens.Update(Time, Alive, Settings.GetTokenCount(Alive.Num(), Bonus), Settings.TokenRotation);
	for (int32 Id = 0; Id < Members.Num(); ++Id)
	{
		FMember& Member = Members[Id];
		Member.bHasToken = Member.bAlive && Tokens.HasToken(Id);
		if (Member.bHasToken)
		{
			Member.ReadyTime = FMath::Max(Member.ReadyTime, Time);
		}
	}
}

void FBalanceEnemyFire::StartAttack(const int32 Id)
{
	const FBalanceAttackCycle& Attack = Enemies[Id].Attack;
	FMember& Member = Members[Id];
	const auto AddHits = [this, &Attack, &Member, Id](const TArray<float>& Times, const FShotDamage& Damage)
	{
		for (const float Time : Times)
		{
			PendingHits.Add({ { Member.ReadyTime + Time, &Damage }, Id, Member.ReadyTime + Attack.CommitTime });
		}
	};
	AddHits(Attack.HitTimes, Attack.Damage);
	AddHits(Attack.BurnTimes, Attack.BurnDamage);
	Member.ReadyTime = Attack.bOnce ? UE_BIG_NUMBER : Member.ReadyTime + FMath::Max(Attack.Length, UBalanceLabSettings::Get().GetFrameTime());
}

int32 FBalanceEnemyFire::FindNextHit() const
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < PendingHits.Num(); ++Index)
	{
		if (Best == INDEX_NONE || PendingHits[Index].Hit.Time < PendingHits[Best].Hit.Time)
		{
			Best = Index;
		}
	}
	return Best;
}

int32 FBalanceEnemyFire::FindNextAttacker() const
{
	int32 Best = INDEX_NONE;
	for (int32 Id = 0; Id < Members.Num(); ++Id)
	{
		if (Members[Id].bHasToken && (Best == INDEX_NONE || Members[Id].ReadyTime < Members[Best].ReadyTime))
		{
			Best = Id;
		}
	}
	return Best;
}
