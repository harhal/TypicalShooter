// A key card for the tests that records what it told its blueprint.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelKeyCard.h"
#include "KeyCardTestActors.generated.h"

UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class AKeyCardTestCard : public ALevelKeyCard
{
	GENERATED_BODY()

public:
	AKeyCardTestCard() { DisplayName = INVTEXT("Key card"); }

	struct FTold
	{
		ELevelKeyCardState State = ELevelKeyCardState::Absent;
		bool bInstant = false;
		bool operator==(const FTold& Other) const = default;
	};
	TArray<FTold> Told;

	virtual void OnCardStateChanged_Implementation(const ELevelKeyCardState NewState, const bool bInstant) override
	{
		Super::OnCardStateChanged_Implementation(NewState, bInstant);
		Told.Add({NewState, bInstant});
	}
};
