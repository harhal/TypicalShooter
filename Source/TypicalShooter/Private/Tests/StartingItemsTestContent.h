// The character's starting set as authored: BP_FirstPersonCharacter's StartingItems (edited by hand, RemoveGenerators R5).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "PowerGrid/StartingInventoryItem.h"

namespace StartingItemsTest
{
	inline const TCHAR* CharacterPath = TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C");

	/** BP_FirstPersonCharacter's StartingItems (empty if the blueprint or the property is missing). */
	inline TArray<FStartingInventoryItem> Get()
	{
		const UClass* Character = LoadClass<UObject>(nullptr, CharacterPath);
		const UObject* Defaults = Character ? Character->GetDefaultObject() : nullptr;
		const FArrayProperty* Property = Defaults ? CastField<FArrayProperty>(Character->FindPropertyByName(TEXT("StartingItems"))) : nullptr;
		const FStructProperty* Inner = Property ? CastField<FStructProperty>(Property->Inner) : nullptr;
		if (!Inner || Inner->Struct != FStartingInventoryItem::StaticStruct())
		{
			return {};
		}
		return *Property->ContainerPtrToValuePtr<TArray<FStartingInventoryItem>>(Defaults);
	}
}

#endif
