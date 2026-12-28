// Whether the team has the key card of the level it is on (BossArena R9, R10), on every machine: the cards of the world report
// here, the HUD follows it. A card gone with its level is forgotten. Knows nothing about levels: a card is any actor.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "UI/CombatHud/KeyCard_Model.h"
#include "KeyCardStatusSubsystem.generated.h"

UCLASS()
class TYPICALSHOOTER_API UKeyCardStatusSubsystem : public UWorldSubsystem, public IKeyCard_Model
{
	GENERATED_BODY()

public:
	void ReportTaken(const AActor& Card);
	void Forget(const AActor& Card);

	virtual bool HasKeyCard() const override { return TakenCard.IsValid(); }
	virtual FHudKeyCardChangedDelegate& GetKeyCardChangedDelegate() override { return KeyCardChanged; }

private:
	TWeakObjectPtr<const AActor> TakenCard;
	FHudKeyCardChangedDelegate KeyCardChanged;
};
