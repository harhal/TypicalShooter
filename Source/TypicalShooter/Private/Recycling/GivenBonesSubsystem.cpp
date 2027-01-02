#include "Recycling/GivenBonesSubsystem.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

const UObject* UGivenBonesSubsystem::WhoIs(const APawn& Human)
{
	const AController* Player = Human.IsPlayerControlled() ? Human.GetController() : nullptr;
	return Player ? static_cast<const UObject*>(Player) : &Human;
}

bool UGivenBonesSubsystem::HasBone(const APawn& Human) const
{
	return !Gave.Contains(WhoIs(Human));
}

void UGivenBonesSubsystem::TakeBone(const APawn& Human)
{
	Gave.Add(WhoIs(Human));
}
