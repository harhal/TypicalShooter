// Shared helpers for TypicalShooter.ItemBuild.* tests: the project's tags and small items made in code.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildFragment.h"
#include "Misc/AutomationTest.h"

namespace ItemBuildFixture
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	inline FGameplayTag Role(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Item.Role.%s"), Name)); }
	inline FGameplayTag Property(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Item.Property.%s"), Name)); }
	inline FGameplayTag Trait(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Item.Trait.%s"), Name)); }

	inline FItemPort Port(const EHexFace Face, const TCHAR* RoleName)
	{
		FItemPort Port;
		Port.Face = Face;
		Port.Role = Role(RoleName);
		return Port;
	}
}

#endif
