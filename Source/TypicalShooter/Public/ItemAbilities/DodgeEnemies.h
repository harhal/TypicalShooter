// The enemies a dodge goes through (ItemUpgrades R53): while it lasts they and the dodging character do not collide. Tells whom it has
// passed. Every machine that moves the character has its own.

#pragma once

#include "CoreMinimal.h"

class ACharacter;

class TYPICALSHOOTER_API FDodgeEnemies
{
public:
	struct FPassed
	{
		ACharacter* Enemy = nullptr;
		/** Of the path, the nearest to the enemy. */
		FVector Location = FVector::ZeroVector;
	};

	/** A living character no player controls. */
	static bool IsEnemy(const AActor* Actor);

	/** Lets Dodger through everybody it may meet; how far to dash, Wanted or as DodgePath::FindEnd says. */
	double Start(ACharacter& Dodger, const FVector& Direction, double Wanted);
	/** Everybody is solid again. */
	void Stop(ACharacter& Dodger);
	/** Enemies whose middle Dodger has got past since it was at Old, each once. */
	TArray<FPassed> TakePassed(const ACharacter& Dodger, const FVector& Old, const FVector& Direction);

private:
	TArray<TWeakObjectPtr<ACharacter>> Ignored;
	TArray<TWeakObjectPtr<ACharacter>> NotPassed;
};
