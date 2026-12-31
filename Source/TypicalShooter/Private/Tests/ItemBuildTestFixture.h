// Shared helpers for TypicalShooter.ItemBuild.* tests: the project's tags and small items made in code.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/ItemProjectile.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "Shooting/ShotProjectile.h"
#include "Misc/AutomationTest.h"

namespace ItemBuildFixture
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	inline FGameplayTag Role(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Item.Role.%s"), Name)); }
	inline FGameplayTag Property(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Item.Property.%s"), Name)); }
	inline FGameplayTag Trait(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Damage.Trait.%s"), Name)); }

	inline FItemPort Port(const EHexFace Face, const TCHAR* RoleName)
	{
		FItemPort Port;
		Port.Face = Face;
		Port.Role = Role(RoleName);
		return Port;
	}

	/** A port that gives the upgrade the base's Name. */
	inline FItemPort GivingPort(const EHexFace Face, const TCHAR* RoleName, const TCHAR* Name)
	{
		FItemPort Made = Port(Face, RoleName);
		Made.Gives.AddTag(Property(Name));
		return Made;
	}

	/** Deeper than any chain of the tests. */
	constexpr int32 Deep = 10;

	inline FItemPropertyChange Change(const TCHAR* Name, const float Value, const EItemContributionKind Kind = EItemContributionKind::Add)
	{
		FItemPropertyChange Change;
		Change.Property = Property(Name);
		Change.Kind = Kind;
		Change.Value = Value;
		return Change;
	}

	inline FItemCondition AtLeast(const TCHAR* Name, const float Minimum)
	{
		FItemCondition Condition;
		Condition.Property = Property(Name);
		Condition.Minimum = Minimum;
		return Condition;
	}

	/** An item with a role of its own (null = none) and ports; must outlive the placements made of it. */
	struct FItem
	{
		FItemBuild_ItemFragment Build;

		FItem(const TCHAR* OwnRole, std::initializer_list<FItemPort> Ports)
		{
			Build.Ports = Ports;
			if (OwnRole)
			{
				Build.Roles.AddTag(ItemBuildFixture::Role(OwnRole));
			}
		}

		void Own(const TCHAR* Name, const float Value)
		{
			FItemOwnProperty& Added = Build.Properties.AddDefaulted_GetRef();
			Added.Property = Property(Name);
			Added.Value = Value;
		}

		/** A contribution of its own, in every role the item has by now; for the test to add conditions to. */
		FItemUpgradeContribution& Give(const TCHAR* Name, const float Value, const EItemContributionKind Kind = EItemContributionKind::Add)
		{
			FItemUpgradeContribution& Added = Build.Contributions.AddDefaulted_GetRef();
			Added.Roles = Build.Roles;
			Added.Changes.Add(Change(Name, Value, Kind));
			return Added;
		}

		/** A contribution that replaces a behaviour of the base, in every role the item has by now. */
		template <typename TBehavior>
		void GiveBehavior(const TBehavior& Behavior)
		{
			FItemUpgradeContribution& Added = Build.Contributions.AddDefaulted_GetRef();
			Added.Roles = Build.Roles;
			Added.Replacements.Add(TInstancedStruct<FItemBehavior>::Make<TBehavior>(Behavior));
		}

		void GiveProjectile(const TSubclassOf<AShotProjectile> ProjectileClass)
		{
			FItemProjectile Projectile;
			Projectile.ProjectileClass = ProjectileClass;
			GiveBehavior(Projectile);
		}

		FItemBuildPlacement At(const int32 Q, const int32 R, const int32 Rotation = 0) const
		{
			return { FHhAxialCoord(Q, R), Rotation, &Build };
		}
	};

	/** The build of the first item, with the project's property limits. */
	inline TArray<FItemBuildValues> SolveFrom(const TArray<FItemBuildPlacement>& Items, const FItemSupply& Supply = FItemSupply())
	{
		return ItemBuildSolver::Solve(Items, ItemUpgradeTree::Build(Items, 0, Deep), *GetDefault<UItemBuildSettings>(), Supply);
	}
}

#endif
