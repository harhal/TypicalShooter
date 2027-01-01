#include "UI/CombatHud/EnemyBarsSubsystem.h"

#include "GameFramework/Actor.h"
#include "ServerClock.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/Health_Model.h"
#include "UI/CombatHud/Stun_Model.h"

namespace EnemyBarsSubsystemPrivate
{
	IHealth_Model* FindHealth(const AActor& Enemy)
	{
		return Cast<IHealth_Model>(Enemy.FindComponentByInterface(UHealth_Model::StaticClass()));
	}

	IStun_Model* FindStun(const AActor& Enemy)
	{
		return Cast<IStun_Model>(Enemy.FindComponentByInterface(UStun_Model::StaticClass()));
	}
}

void UEnemyBarsSubsystem::Track(const AActor& Enemy)
{
	IHealth_Model* Health = EnemyBarsSubsystemPrivate::FindHealth(Enemy);
	if (!Health || Find(&Enemy))
	{
		return;
	}
	Enemies.AddDefaulted_GetRef().Actor = &Enemy;
	Health->GetHudHealthChangedDelegate().AddUObject(this, &UEnemyBarsSubsystem::HandleHealthChanged, TWeakObjectPtr<const AActor>(&Enemy));
	HandleHealthChanged(&Enemy);
	if (IStun_Model* Stun = EnemyBarsSubsystemPrivate::FindStun(Enemy))
	{
		Stun->GetHudStunChangedDelegate().AddUObject(this, &UEnemyBarsSubsystem::HandleStunChanged, TWeakObjectPtr<const AActor>(&Enemy));
		HandleStunChanged(&Enemy);
	}
}

void UEnemyBarsSubsystem::Forget(const AActor& Enemy)
{
	if (IHealth_Model* Health = EnemyBarsSubsystemPrivate::FindHealth(Enemy))
	{
		Health->GetHudHealthChangedDelegate().RemoveAll(this);
	}
	if (IStun_Model* Stun = EnemyBarsSubsystemPrivate::FindStun(Enemy))
	{
		Stun->GetHudStunChangedDelegate().RemoveAll(this);
	}
	if (Enemies.RemoveAll([&Enemy](const FHudEnemy& Each) { return Each.Actor == &Enemy; }) > 0)
	{
		ChangedDelegate.Broadcast();
	}
}

void UEnemyBarsSubsystem::HandleHealthChanged(const TWeakObjectPtr<const AActor> Enemy)
{
	if (FHudEnemy* Found = Find(Enemy.Get()))
	{
		Found->Bars.SetHealth(EnemyBarsSubsystemPrivate::FindHealth(*Enemy)->GetHudHealth(), ServerClock::Now(GetWorld()), UCombatHudSettings::Get().EnemyBars);
		ChangedDelegate.Broadcast();
	}
}

void UEnemyBarsSubsystem::HandleStunChanged(const TWeakObjectPtr<const AActor> Enemy)
{
	if (FHudEnemy* Found = Find(Enemy.Get()))
	{
		Found->Bars.SetStun(EnemyBarsSubsystemPrivate::FindStun(*Enemy)->GetHudStun());
		ChangedDelegate.Broadcast();
	}
}

FHudEnemy* UEnemyBarsSubsystem::Find(const AActor* Enemy)
{
	return Enemy ? Enemies.FindByPredicate([Enemy](const FHudEnemy& Each) { return Each.Actor == Enemy; }) : nullptr;
}
