// What every enemy body with states (UEnemyBodyStateComponent) must tell its animation, whatever its ability is: the scenarios
// of the summoner's and the caster's body tests.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AEnemyCharacter;
class FAutomationTestBase;

namespace EnemyBodyStateScenarios
{
	struct FType
	{
		TSubclassOf<AEnemyCharacter> Class;
		FGameplayTag Ability;
		/** How long a use lasts. */
		TFunction<float(const AEnemyCharacter&)> UseTime;
	};

	/** In a bare world the state follows the ability, the stagger and the death, every change told once. */
	bool TestStates(FAutomationTestBase& Test, const FType& Type);

	/** In a bare world a hit tells where the shot flew in the enemy's own space. */
	bool TestHits(FAutomationTestBase& Test, const FType& Type);

	/** In Play In Editor as a listen server the client's copy is told the same; latent. */
	bool TestReplicates(FAutomationTestBase& Test, const FType& Type);

	/** The same for an enemy whose body tells only hits: its client's copy is told of the shot, staggers and has the layer that
	 *  shows it; latent. */
	bool TestHitsReplicate(FAutomationTestBase& Test, TSubclassOf<AEnemyCharacter> Class);

	/** What the server does to an enemy, and how its client's copy shows it. */
	struct FShown
	{
		FString What;
		TFunction<void(AEnemyCharacter&)> Do;
		TFunction<bool(const AEnemyCharacter&)> Seen;
	};

	/** In Play In Editor as a listen server the client's copy shows one after another; latent. */
	bool TestShown(FAutomationTestBase& Test, TSubclassOf<AEnemyCharacter> Class, const TArray<FShown>& Steps);
}

#endif
