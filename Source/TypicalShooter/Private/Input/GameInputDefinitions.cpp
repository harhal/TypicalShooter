#include "Input/GameInputDefinitions.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Input/GameInputSettings.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"
#include "TypicalShooter.h"

namespace GameInputPrivate
{
	const EGameInputContext Contexts[] = {EGameInputContext::Gameplay, EGameInputContext::Attack, EGameInputContext::Inventory,
		EGameInputContext::Dialog};

	/** The context's mappings (none if the asset is missing); a reference into the asset, never a copy. */
	const TArray<FEnhancedActionKeyMapping>& GetMappings(const EGameInputContext Context)
	{
		static const TArray<FEnhancedActionKeyMapping> None;
		const UInputMappingContext* Asset = GameInput::LoadContext(Context);
		return Asset ? Asset->GetMappings() : None;
	}

	bool IsAction(const FEnhancedActionKeyMapping& Mapping, const FName Action)
	{
		return Mapping.Action && Mapping.Action->GetFName() == Action;
	}

	/** The action's first keyboard / mouse mapping and its slot (index among the action's mappings in that context). */
	const FEnhancedActionKeyMapping* FindKeyboardMapping(const FName Action, int32& OutSlot)
	{
		for (const EGameInputContext Context : Contexts)
		{
			int32 Slot = 0;
			for (const FEnhancedActionKeyMapping& Mapping : GetMappings(Context))
			{
				if (!IsAction(Mapping, Action))
				{
					continue;
				}
				if (!Mapping.Key.IsGamepadKey())
				{
					OutSlot = Slot;
					return &Mapping;
				}
				++Slot;
			}
		}
		return nullptr;
	}
}

FName GameInput::GetActionName(const EGameInputAction Action)
{
	return FName(GetDefault<UGameInputSettings>()->Actions.FindRef(Action).GetAssetName());
}

FName GameInput::GetContextName(const EGameInputContext Context)
{
	return FName(GetDefault<UGameInputSettings>()->Contexts.FindRef(Context).GetAssetName());
}

TConstArrayView<EGameInputContext> GameInput::GetContexts()
{
	return GameInputPrivate::Contexts;
}

UInputAction* GameInput::LoadAction(const EGameInputAction Action)
{
	UInputAction* Asset = GetDefault<UGameInputSettings>()->Actions.FindRef(Action).LoadSynchronous();
	UE_CLOG(!Asset, LogTypicalShooter, Error, TEXT("GameInput: no input action %s (Project Settings -> Game -> Game Input)"),
		*UEnum::GetValueAsString(Action));
	return Asset;
}

UInputAction* GameInput::LoadAction(const FName Name)
{
	for (const TPair<EGameInputAction, TSoftObjectPtr<UInputAction>>& Each : GetDefault<UGameInputSettings>()->Actions)
	{
		if (FName(Each.Value.GetAssetName()) == Name)
		{
			return LoadAction(Each.Key);
		}
	}
	UE_LOG(LogTypicalShooter, Error, TEXT("GameInput: %s is no action of the game (Project Settings -> Game -> Game Input)"), *Name.ToString());
	return nullptr;
}

UInputMappingContext* GameInput::LoadContext(const EGameInputContext Context)
{
	UInputMappingContext* Asset = GetDefault<UGameInputSettings>()->Contexts.FindRef(Context).LoadSynchronous();
	UE_CLOG(!Asset, LogTypicalShooter, Error, TEXT("GameInput: no mapping context %s (Project Settings -> Game -> Game Input)"),
		*UEnum::GetValueAsString(Context));
	return Asset;
}

TArray<const UInputAction*> GameInput::GetMappableActions()
{
	TArray<const UInputAction*> Actions;
	for (const EGameInputContext Context : GetContexts())
	{
		for (const FEnhancedActionKeyMapping& Mapping : GameInputPrivate::GetMappings(Context))
		{
			if (Mapping.Action && Mapping.Action->GetPlayerMappableKeySettings())
			{
				Actions.AddUnique(Mapping.Action);
			}
		}
	}
	return Actions;
}

FName GameInput::GetMappingName(const UInputAction& Action)
{
	const UPlayerMappableKeySettings* Settings = Action.GetPlayerMappableKeySettings();
	return Settings ? Settings->Name : NAME_None;
}

EPlayerMappableKeySlot GameInput::GetKeyboardSlot(const FName Action)
{
	int32 Slot = 0;
	return GameInputPrivate::FindKeyboardMapping(Action, Slot) ? static_cast<EPlayerMappableKeySlot>(Slot) : EPlayerMappableKeySlot::Unspecified;
}

FKey GameInput::GetDefaultKeyboardKey(const FName Action)
{
	int32 Slot = 0;
	const FEnhancedActionKeyMapping* Mapping = GameInputPrivate::FindKeyboardMapping(Action, Slot);
	return Mapping ? Mapping->Key : EKeys::Invalid;
}

FKey GameInput::FindGamepadKey(const EGameInputContext Context, const FName Action)
{
	const FEnhancedActionKeyMapping* Mapping = GameInputPrivate::GetMappings(Context).FindByPredicate(
		[Action](const FEnhancedActionKeyMapping& Each) { return GameInputPrivate::IsAction(Each, Action) && Each.Key.IsGamepadKey(); });
	return Mapping ? Mapping->Key : EKeys::Invalid;
}

FKey GameInput::FindKeyInAnyContext(const FName Action, const bool bGamepad)
{
	TArray<FAssetData> Contexts;
	FAssetRegistryModule::GetRegistry().GetAssetsByClass(UInputMappingContext::StaticClass()->GetClassPathName(), Contexts);
	Contexts.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
	for (const FAssetData& Asset : Contexts)
	{
		const UInputMappingContext* Context = Cast<UInputMappingContext>(Asset.GetAsset());
		const FEnhancedActionKeyMapping* Mapping = Context ? Context->GetMappings().FindByPredicate([Action, bGamepad](const FEnhancedActionKeyMapping& Each)
			{ return GameInputPrivate::IsAction(Each, Action) && Each.Key.IsGamepadKey() == bGamepad; }) : nullptr;
		if (Mapping)
		{
			return Mapping->Key;
		}
	}
	return EKeys::Invalid;
}

FText GameInput::GetKeyLabel(const FKey& Key)
{
	const FText* Label = GetDefault<UGameInputSettings>()->KeyLabels.Find(Key);
	return Label ? *Label : Key.GetDisplayName(false);
}
