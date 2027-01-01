// The theatrical mask of a demon (Docs/Features/DemonMasks.md): the part named Mask in its blueprint and how far it is distorted,
// read from its shape and its material, so it needs no renderer.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Tests/MaterializationLook.h"

namespace DemonMaskLook
{
	inline const TCHAR* Shape = TEXT("Distorted");

	inline USkeletalMeshComponent* Find(const AActor& Demon)
	{
		for (USkeletalMeshComponent* Part : TInlineComponentArray<USkeletalMeshComponent*>(&Demon))
		{
			if (Part->GetFName() == FName(TEXT("Mask")))
			{
				return Part;
			}
		}
		return nullptr;
	}

	/** 0: benevolent, 1: distorted; a little more while it snaps. */
	inline float GetShape(const USkeletalMeshComponent& Mask) { return Mask.GetMorphTarget(Shape); }

	/** The same of its cracks and glow. */
	inline float GetPaint(const USkeletalMeshComponent& Mask)
	{
		const UMaterialInterface* Material = Mask.GetMaterial(0);
		return Material ? MaterializationLook::ReadScalar(*Material, TEXT("Distort")) : -1.f;
	}

	/** The mask is a part whose every LOD can be distorted. */
	inline void TestMask(FAutomationTestBase& Test, const AActor& Demon)
	{
		const USkeletalMeshComponent* Mask = Find(Demon);
		const USkeletalMesh* Mesh = Mask ? Mask->GetSkeletalMeshAsset() : nullptr;
		if (!Test.TestNotNull(TEXT("Wears a mask"), Mesh))
		{
			return;
		}
		const UMorphTarget* Distorted = Mesh->FindMorphTarget(Shape);
		if (Test.TestNotNull(TEXT("The mask has a distorted shape"), Distorted))
		{
			for (int32 Lod = 0; Lod < Mesh->GetLODNum(); ++Lod)
			{
				Test.TestTrue(FString::Printf(TEXT("... in LOD %d"), Lod), Distorted->HasDataForLOD(Lod));
			}
		}
		Test.TestEqual(TEXT("The mask is benevolent at rest"), GetShape(*Mask), 0.f);
		Test.TestEqual(TEXT("... its cracks do not show"), GetPaint(*Mask), 0.f);
	}
}

#endif
