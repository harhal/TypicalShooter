// Who has given a bone on this level (ServiceRobots R17d): everybody gives one, whoever takes it. Server only.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "GivenBonesSubsystem.generated.h"

UCLASS()
class TYPICALSHOOTER_API UGivenBonesSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Human still has a bone to give. */
	bool HasBone(const APawn& Human) const;

	void TakeBone(const APawn& Human);

private:
	/** A player stays the same person in a new body. */
	static const UObject* WhoIs(const APawn& Human);

	TSet<TWeakObjectPtr<const UObject>> Gave;
};
