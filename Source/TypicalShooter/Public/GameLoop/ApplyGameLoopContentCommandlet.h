// Editor commandlet of the game loop's content (GameLoop R1):
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyGameLoopContent -unattended -nopause
// - /Game/Levels/Maps/Common/Common/Common/Lvl_Lobby, made once (then filled by hand; a rerun keeps it): environment, a grey floor, the five
//   lobby stations in an arc in front of the player start, the run lift behind it;
// - Project Settings: Game Loop LobbyMap = Lvl_Lobby, RunMap = /Game/Levels/Maps/Common/Common/Common/Lvl_Rooms (DefaultGame.ini).
// Maps & Modes GameDefaultMap = Lvl_Lobby is set in DefaultEngine.ini by hand (writing that section from code rewrites
// it whole); the editor startup map stays Lvl_FirstPerson.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyGameLoopContentCommandlet.generated.h"

namespace GameLoopContent
{
	inline const TCHAR* LobbyMapPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Lobby");
	inline const TCHAR* RunMapPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");
}

UCLASS()
class TYPICALSHOOTER_API UApplyGameLoopContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
