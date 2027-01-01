// What the player of this machine has chosen in the menu; kept in GameUserSettings.ini between the sessions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PlayerOptions.generated.h"

UCLASS(Config = GameUserSettings)
class TYPICALSHOOTER_API UPlayerOptions : public UObject
{
	GENERATED_BODY()

public:
	static UPlayerOptions& Get() { return *GetMutableDefault<UPlayerOptions>(); }

	/** The bars over the enemies (push and stun R20d); the outline of a stunned one stays. */
	bool ShowsEnemyBars() const { return !bHideEnemyBars; }
	void SetShowsEnemyBars(bool bShow);
	/** They have been switched on or off. */
	FSimpleMulticastDelegate OnEnemyBarsSwitched;

private:
	UPROPERTY(Config)
	bool bHideEnemyBars = false;
};
