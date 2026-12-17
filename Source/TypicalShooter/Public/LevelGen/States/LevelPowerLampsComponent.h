// The power lamps of a level object (TileStates R38b-R38e): a row showing how far its sources are - a lamp per trigger of a
// puzzle and for its follow-up fight, one per mechanism. Part of the object's prefab: the object decides where the row is and
// how big; without sources to show it is empty. A trigger counted now fires a short laser at the lamp it lights (R38c),
// found out on every machine from the replicated states.

#pragma once

#include "CoreMinimal.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "LevelPowerLampsComponent.generated.h"

class AArenaPuzzle;
class ALevelPowerBeam;
class ULevelStateComponent;

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelPowerLampsComponent : public UStateIndicatorComponent
{
	GENERATED_BODY()

public:
	ULevelPowerLampsComponent();

	/** Shows only the sources on its own side (X) of the owner: a door has a row on each side (R38d). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Lamps")
	bool bOwnSideOnly = false;

	/** How long the laser of a counted trigger stays (R38c). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Lamps", meta = (ClampMin = 0, Units = "s"))
	float BeamTime = 1.f;

	/** Shows the sources of States, whatever they become. */
	void Follow(ULevelStateComponent& States);

	/** Shows these sources: for an object whose own state does not replicate (a reward point's tile). */
	void ShowSources(const TArray<ULevelStateComponent*>& InSources);

	/** A lamp of the row stands for this puzzle or mechanism. */
	bool IsShowing(const ULevelStateComponent& Source) const;

	/** The laser shown last, null once it is gone. */
	ALevelPowerBeam* GetBeam() const { return Beam.Get(); }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Finds the puzzles and mechanisms behind the sources and listens to everything on the way. */
	void Relink();
	/** Source itself, or for one without lamps of its own (a called elevator) its sources. */
	void AddShown(ULevelStateComponent& Source);
	bool IsOnOwnSide(const ULevelStateComponent& Source) const;
	void Unlink();
	void Refresh();
	/** Index of the puzzle's first lamp in the row. */
	int32 GetFirstLamp(const AArenaPuzzle& Puzzle) const;
	void OnTriggerChanged(ULevelStateComponent* Trigger, TWeakObjectPtr<AArenaPuzzle> Puzzle);

	TWeakObjectPtr<ULevelStateComponent> Followed;
	TArray<TWeakObjectPtr<ULevelStateComponent>> Roots;
	TArray<TWeakObjectPtr<const ULevelStateComponent>> Shown;
	/** Everything listened to. */
	TArray<TWeakObjectPtr<ULevelStateComponent>> Linked;
	TWeakObjectPtr<ALevelPowerBeam> Beam;
};
