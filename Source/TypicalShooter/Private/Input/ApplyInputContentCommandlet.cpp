#include "Input/ApplyInputContentCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR
#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UI/Style/HudAssetPackages.h"

namespace ApplyInputContentPrivate
{
	FString PackageOf(const FString& ObjectPath)
	{
		FString Package;
		ObjectPath.Split(TEXT("."), &Package, nullptr);
		return Package;
	}

	bool WriteActions(TMap<FName, UInputAction*>& OutActions)
	{
		bool bOk = true;
		for (const FGameInputActionDef& Def : GameInput::GetActions())
		{
			if (Def.ExistingPath)
			{
				UInputAction* Existing = LoadObject<UInputAction>(nullptr, Def.ExistingPath);
				UE_CLOG(!Existing, LogTypicalShooter, Error, TEXT("ApplyInputContent: missing %s"), Def.ExistingPath);
				bOk &= Existing != nullptr;
				OutActions.Add(Def.Name, Existing);
				continue;
			}
			UInputAction* Action = HudAssetPackages::FindOrCreate<UInputAction>(PackageOf(GameInput::GetActionPath(Def)));
			GameInput::ApplyAction(*Action, Def);
			bOk &= HudAssetPackages::Save(*Action);
			OutActions.Add(Def.Name, Action);
		}
		return bOk;
	}

	bool WriteContexts(const TMap<FName, UInputAction*>& Actions)
	{
		bool bOk = true;
		for (const FGameInputContextDef& Def : GameInput::GetContexts())
		{
			UInputMappingContext* Context = HudAssetPackages::FindOrCreate<UInputMappingContext>(PackageOf(GameInput::GetContextPath(Def)));
			GameInput::FillContext(*Context, Def, [&Actions](const FName Name) -> const UInputAction* { return Actions.FindRef(Name); });
			bOk &= HudAssetPackages::Save(*Context);
		}
		return bOk;
	}
}
#endif

int32 UApplyInputContentCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	TMap<FName, UInputAction*> Actions;
	const bool bActions = ApplyInputContentPrivate::WriteActions(Actions);
	const bool bContexts = ApplyInputContentPrivate::WriteContexts(Actions);
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyInputContent: %d actions, %d contexts"), Actions.Num(), GameInput::GetContexts().Num());
	return bActions && bContexts ? 0 : 1;
#else
	return 1;
#endif
}
