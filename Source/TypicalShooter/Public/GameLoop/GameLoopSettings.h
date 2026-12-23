// Project-wide game loop settings (Project Settings -> Game -> Game Loop): the lobby, the run's end.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameLoopSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Loop"))
class TYPICALSHOOTER_API UGameLoopSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Where a run's end brings the players (GameLoop R14, R15). Unset: a won run starts a new one in place. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby", meta = (AllowedClasses = "/Script/Engine.World"))
	FSoftObjectPath LobbyMap;

	/** Seconds the run's end screen shows before the players go to the lobby. */
	UPROPERTY(Config, EditAnywhere, Category = "Run End", meta = (ClampMin = 0, Units = "s"))
	float RunEndDelay = 0.f;

	/** Travel URL of the lobby: its package name; empty when LobbyMap is unset. */
	FString GetLobbyURL() const;

	/** Where the lobby's run lift takes the players (GameLoop R8). Unset: the lift never departs. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby", meta = (AllowedClasses = "/Script/Engine.World"))
	FSoftObjectPath RunMap;

	/** The run map's package name; empty when RunMap is unset. */
	FString GetRunMapURL() const;

	/** Order of the screens on the viewport, higher = on top: the pause menu and the stations, the end of a run. */
	UPROPERTY(Config, EditAnywhere, Category = "Layers")
	int32 DialogLayer = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Layers")
	int32 RunEndLayer = 0;
};
