// Shared helpers for TypicalShooter.ItemBuild.* tests: the project's tags and small items made in code.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemUpgradeTree.h"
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

	/** Deeper than any chain of the tests. */
	constexpr int32 Deep = 10;

	/** An item with a role of its own (null = none) and ports; must outlive the placements made of it. */
	struct FItem
	{
		FItemBase_ItemFragment Base;
		FItemUpgrade_ItemFragment Upgrade;

		FItem(const TCHAR* OwnRole, std::initializer_list<FItemPort> Ports)
		{
			Base.Ports = Ports;
			if (OwnRole)
			{
				Upgrade.Role = ItemBuildFixture::Role(OwnRole);
			}
		}

		FItemBuildPlacement At(const int32 Q, const int32 R, const int32 Rotation = 0) const
		{
			return { FHhAxialCoord(Q, R), Rotation, &Base, &Upgrade };
		}
	};
}

#endif
