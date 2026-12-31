// A centaur for the tests that records the stuns it told its blueprint.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "CentaurTestActors.generated.h"

UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ACentaurTestBoss : public AEnemyCentaur
{
	GENERATED_BODY()

public:
	/** The parameters of OnStunChanged. */
	struct FTold
	{
		bool bStunned = false;
		bool bInstant = false;
		bool operator==(const FTold& Other) const = default;
	};
	TArray<FTold> Told;

	virtual void ProcessEvent(UFunction* Function, void* Parms) override
	{
		if (Function->GetFName() == GET_FUNCTION_NAME_CHECKED(AEnemyCentaur, OnStunChanged))
		{
			Told.Add(*static_cast<const FTold*>(Parms));
		}
		Super::ProcessEvent(Function, Parms);
	}
};
