// Listen server PIE for networked flow tests: switches the editor play settings to a listen server with a client in one
// process and restores the user's settings afterwards; finds the PIE worlds by net mode.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Settings/LevelEditorPlaySettings.h"

namespace NetPIETest
{
	struct FPlaySettings
	{
		EPlayNetMode NetMode = PIE_Standalone;
		int32 Clients = 1;
		bool bOneProcess = true;

		static FPlaySettings Read()
		{
			const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
			FPlaySettings Result;
			Settings->GetPlayNetMode(Result.NetMode);
			Settings->GetPlayNumberOfClients(Result.Clients);
			Settings->GetRunUnderOneProcess(Result.bOneProcess);
			return Result;
		}

		/** Listen server + one client in the editor process. */
		static FPlaySettings ListenServerWithClient() { return { PIE_ListenServer, 2, true }; }

		void Apply() const
		{
			ULevelEditorPlaySettings* Settings = GetMutableDefault<ULevelEditorPlaySettings>();
			Settings->SetPlayNetMode(NetMode);
			Settings->SetPlayNumberOfClients(Clients);
			Settings->SetRunUnderOneProcess(bOneProcess);
		}
	};

	/** The PIE world running with NetMode (NM_Client / NM_ListenServer), if any. */
	inline UWorld* FindWorld(const ENetMode NetMode)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
			if (World && World->GetNetMode() == NetMode)
			{
				return World;
			}
		}
		return nullptr;
	}
}

#endif
