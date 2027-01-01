// Project-wide game loop settings (Project Settings -> Game -> Game Loop): the lobby, the run's end.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameLoop/LobbyStation.h"
#include "GameLoop/PauseMenu.h"
#include "GameLoop/RunSession.h"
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

	/** URL option that carries the run seed to the run map. */
	UPROPERTY(Config, EditAnywhere, Category = "Travel")
	FString RunSeedOption;

	/** {0} = map, {1} = RunSeedOption, {2} = seed; the engine reads options as ?Name=Value. */
	UPROPERTY(Config, EditAnywhere, Category = "Travel")
	FString RunURLFormat;

	/** Names of the stations without a name of their own. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	TMap<ELobbyStationKind, FText> StationNames;

	/** Priority of the dialogs' input context (pause menu, station screens) over the game's ones. */
	UPROPERTY(Config, EditAnywhere, Category = "Input")
	int32 DialogContextPriority = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText PauseMenuTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	TMap<EPauseMenuItem, FText> PauseMenuItems;

	/** The state of an item that is a switch, the {0} of its text. */
	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText SwitchOnText;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText SwitchOffText;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText PauseMenuHints;

	/** The page that asks before the shift is left. */
	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText ClockOutTitle;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText ClockOutWarning;

	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText ClockOutHints;

	/** Order of the screens on the viewport, higher = on top: the pause menu and the stations, the end of a run. */
	UPROPERTY(Config, EditAnywhere, Category = "Layers")
	int32 DialogLayer = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Layers")
	int32 RunEndLayer = 0;

	/** The selected row: {0} = its text. */
	UPROPERTY(Config, EditAnywhere, Category = "Pause Menu")
	FText SelectedItemFormat;

	/** A station that does nothing yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	FText StationSoonText;

	/** {0} = the meta currency. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	FText CurrencyFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	FText ShopEmptyText;

	/** On the contracts board. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	FText MainContractText;

	/** Keys that close a station's screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Lobby")
	FText StationHints;

	UPROPERTY(Config, EditAnywhere, Category = "Run End")
	TMap<ERunOutcome, FText> RunEndTitles;

	/** Under the title. */
	UPROPERTY(Config, EditAnywhere, Category = "Run End")
	TMap<ERunOutcome, FText> RunEndLines;
};
