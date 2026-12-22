#include "BalanceLab/BalanceEnemyFire.h"

#include "BalanceLab/BalanceEnemy.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyLevelSettings.h"

FBalanceEnemyFire::FBalanceEnemyFire(const FBalanceEnemy& Enemy, const int32 Count) : Level(Enemy.Level)
{
	Clocks.Init(FBalanceWeaponClock(Enemy.Attack), FMath::Max(Count, 0));
}

void FBalanceEnemyFire::UpdateTokens()
{
	const UEnemyCoordinationSettings& Settings = *GetDefault<UEnemyCoordinationSettings>();
	TArray<FEnemyTokenCandidate> Candidates;
	for (int32 Id = 0; Id < Clocks.Num(); ++Id)
	{
		FEnemyTokenCandidate& Candidate = Candidates.AddDefaulted_GetRef();
		Candidate.Id = Id;
		Candidate.bSeesTarget = true;
	}
	const int32 Bonus = GetDefault<UEnemyLevelSettings>()->GetTokenBonus(Level);
	Tokens.Update(Time, Candidates, Settings.GetTokenCount(Candidates.Num(), Bonus), Settings.TokenRotation);
}

TArray<float> FBalanceEnemyFire::Advance()
{
	UpdateTokens();
	const float End = Time + FMath::Max(GetDefault<UEnemyCoordinationSettings>()->UpdateInterval, 0.05f);
	TArray<float> Shots;
	for (int32 Id = 0; Id < Clocks.Num(); ++Id)
	{
		FBalanceWeaponClock& Clock = Clocks[Id];
		const bool bHasToken = Tokens.HasToken(Id);
		if (bHasToken && !Clock.IsMidBurst())
		{
			Clock.Press(Time);
		}
		// Without the token a started burst is still fired to its end.
		while (Clock.GetNextShotTime() < End && (bHasToken || Clock.IsMidBurst()))
		{
			Shots.Add(Clock.Fire());
		}
	}
	Shots.Sort();
	Time = End;
	return Shots;
}
