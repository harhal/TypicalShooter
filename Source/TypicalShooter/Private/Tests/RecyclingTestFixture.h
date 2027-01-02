// Shared by the tests of recycling: items, a type of station, robots that are nothing but cargo.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "Items/ItemDefinition.h"
#include "ItemsContainer.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingStation.h"
#include "Recycling/RecyclingStationType.h"
#include "Recycling/RecyclingTags.h"
#include "Tests/InventoryTestFixture.h"
#include "Tests/ShootingTestFixture.h"
#include "UObject/StrongObjectPtr.h"

namespace RecyclingTest
{
	inline UItemDefinition* MakeItem(const TCHAR* Name)
	{
		UItemDefinition* Item = NewObject<UItemDefinition>();
		Item->Manifest = InventoryCoreTest::NamedManifest(Name);
		FStack_ItemFragment Stack;
		Stack.MaxCount = 10;
		Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FStack_ItemFragment>(Stack));
		return Item;
	}

	/** One chrome for a unit of scrap, one bone for a bone; 2 s; locked after two robots. */
	struct FKind
	{
		TStrongObjectPtr<UItemDefinition> Chrome{MakeItem(TEXT("Chrome"))};
		TStrongObjectPtr<UItemDefinition> Bone{MakeItem(TEXT("Bone"))};
		TStrongObjectPtr<URecyclingStationType> Type{NewObject<URecyclingStationType>()};

		FKind()
		{
			Type->BayShape = RecyclingTags::Bay_Scavenger;
			Type->Outputs = {{RecyclingTags::Cargo_Scrap, Chrome.Get(), 1.f}, {RecyclingTags::Cargo_Bone, Bone.Get(), 1.f}};
			Type->ProcessingTime = 2.f;
			Type->RunsUntilLocked = 2;
		}
	};

	struct FScene
	{
		const FKind Kind;
		const ShootingTest::FWorldFixture F{true};
		ARecyclingStation* Station = nullptr;

		explicit FScene(const int32 TrayRadius = 2)
		{
			Station = F.World->SpawnActorDeferred<ARecyclingStation>(ARecyclingStation::StaticClass(), FTransform::Identity);
			Station->Type = Kind.Type.Get();
			Station->TrayClass = AItemsContainer::StaticClass();
			Station->FinishSpawning(FTransform::Identity);
			if (Station->GetTray())
			{
				Station->GetTray()->InventoryComponent->SetGridRadius(TrayRadius);
			}
		}

		UCargoComponent& MakeRobot(const FGameplayTag& Shape = RecyclingTags::Bay_Scavenger) const
		{
			return *F.SpawnWithComponent<UCargoComponent>([&Shape](UCargoComponent& Cargo)
			{
				Cargo.Capacity = 4.f;
				Cargo.BayShape = Shape;
			});
		}

		/** A robot with that much scrap went in and was processed. */
		bool Recycle(const float Scrap) const
		{
			UCargoComponent& Robot = MakeRobot();
			Robot.Add(RecyclingTags::Cargo_Scrap, Scrap);
			const bool bAbsorbed = Station->Absorb(*Robot.GetOwner());
			F.Tick(Kind.Type->ProcessingTime + 0.1f);
			return bAbsorbed;
		}

		int32 CountInTray(const TCHAR* Name) const
		{
			int32 Count = 0;
			for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Station->GetTray() ? Station->GetTray()->GetPlacedItems() : TArray<TPair<UInventoryItem*, FHhAxialCoord>>())
			{
				Count += InventoryCoreTest::NameOf(Placed.Key) == Name ? Placed.Key->GetItemCount() : 0;
			}
			return Count;
		}
	};
}

#endif
