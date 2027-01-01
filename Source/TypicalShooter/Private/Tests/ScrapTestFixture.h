// Shared by the tests of scrap: settings of their own in place of the project's, and a pile of eight simple pieces.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Scrap/ScrapPiecesComponent.h"
#include "Scrap/ScrapPileShape.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Scrap/ScrapSettings.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestScrapPile.h"
#include "UObject/StrongObjectPtr.h"

namespace ScrapTest
{
	/** While it lives a full pile is eight pieces, cubes and balls in turn, each 10 cm aside of and over the one before. */
	struct FSettingsScope
	{
		TStrongObjectPtr<UScrapPileShape> Shape{NewObject<UScrapPileShape>()};
		TStrongObjectPtr<UScrapSettings> Before{DuplicateObject(GetDefault<UScrapSettings>(), GetTransientPackage())};

		FSettingsScope()
		{
			UStaticMesh* Kinds[] = {LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))};
			for (int32 Index = 0; Index < 8; ++Index)
			{
				Shape->Pieces.Add({Kinds[Index % 2], FTransform(FVector(10.0 * Index, 0.0, 10.0 * Index))});
			}
			ATestScrapPile::TestShape = Shape.Get();
			UScrapSettings& Settings = Get();
			Settings.PileClass = ATestScrapPile::StaticClass();
			Settings.MaxPiles = 5;
			Settings.FloorReach = 500.f;
			Settings.MergeDistance = 100.f;
			Settings.FreeDistance = 50.f;
			Settings.ScatterDistance = 80.f;
			Settings.ScatterTries = 6;
		}

		~FSettingsScope()
		{
			UEngine::CopyPropertiesForUnrelatedObjects(Before.Get(), &Get());
			ATestScrapPile::TestShape = nullptr;
		}

		static UScrapSettings& Get() { return *GetMutableDefault<UScrapSettings>(); }
	};

	/** A playing world with a floor. */
	struct FScene
	{
		const FSettingsScope Scope;
		const ShootingTest::FWorldFixture F{true};

		FScene() { EnemiesTest::SpawnFloor(F); }

		UScrapPileSubsystem& Scrap() const { return *F.World->GetSubsystem<UScrapPileSubsystem>(); }

		bool Leave(const float Amount, const FVector& Floor = FVector::ZeroVector) const { return Scrap().Leave(Amount, Floor + FVector(0.0, 0.0, 100.0), 0.0); }

		/** What every pile holds, the oldest first. */
		TArray<float> Amounts() const
		{
			TArray<float> Found;
			for (const AScrapPile* Pile : Scrap().GetPiles())
			{
				Found.Add(Pile->GetAmount());
			}
			return Found;
		}

		float Total() const
		{
			float Sum = 0.f;
			for (const float Amount : Amounts())
			{
				Sum += Amount;
			}
			return Sum;
		}
	};

	/** Where the seen pieces of the pile are, in the world. */
	inline TArray<FVector> SeenPieces(const AScrapPile& Pile)
	{
		TArray<FVector> Found;
		for (const UInstancedStaticMeshComponent* Kind : TInlineComponentArray<UInstancedStaticMeshComponent*>(&Pile))
		{
			for (int32 Index = 0; Index < Kind->GetInstanceCount(); ++Index)
			{
				FTransform Place;
				Kind->GetInstanceTransform(Index, Place, true);
				Found.Add(Place.GetLocation());
			}
		}
		return Found;
	}
}

#endif
