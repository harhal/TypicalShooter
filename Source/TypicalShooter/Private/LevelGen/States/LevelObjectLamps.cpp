#include "LevelGen/States/LevelObjectLamps.h"

#include "GameFramework/Actor.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "StateIndicators/StateIndicatorComponent.h"

TArray<UStateIndicatorComponent*> LevelObjectLamps::GetStateRows(const AActor& Object)
{
	TArray<UStateIndicatorComponent*> Rows;
	Object.GetComponents(Rows);
	Rows.RemoveAll([](const UStateIndicatorComponent* Row) { return Row->IsA<ULevelPowerLampsComponent>(); });
	return Rows;
}

TArray<ULevelPowerLampsComponent*> LevelObjectLamps::GetPowerRows(const AActor& Object)
{
	TArray<ULevelPowerLampsComponent*> Rows;
	Object.GetComponents(Rows);
	return Rows;
}

void LevelObjectLamps::ShowState(const AActor& Object, const EStateIndicator State)
{
	for (UStateIndicatorComponent* Row : GetStateRows(Object))
	{
		Row->SetState(State);
	}
}

void LevelObjectLamps::FollowSources(const AActor& Object, ULevelStateComponent& States)
{
	for (ULevelPowerLampsComponent* Row : GetPowerRows(Object))
	{
		Row->Follow(States);
	}
}
