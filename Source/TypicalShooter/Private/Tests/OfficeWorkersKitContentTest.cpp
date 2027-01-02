// The kit of office workers set by hand in its asset is whole (OfficeWorkers R1-R3, R5, R7, R8, R20-R26).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/MorphTarget.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "OfficeWorkers/OfficeWorkerActivity.h"
#include "OfficeWorkers/OfficeWorkerLooks.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/OfficeWorkersTestKit.h"

namespace OfficeWorkersKitContentTest
{
	constexpr int32 Levels = 4;

	/** The morph is there on every level, or on none (a part that has nothing to do with it). */
	bool HasMorphOnEveryLevel(const USkeletalMesh& Mesh, FName Name)
	{
		const UMorphTarget* Morph = Mesh.FindMorphTarget(Name);
		for (int32 Level = 0; Morph && Level < Mesh.GetLODNum(); ++Level)
		{
			if (!Morph->HasDataForLOD(Level))
			{
				return false;
			}
		}
		return Morph != nullptr;
	}

	/** Mechanical limbs are the same size on bodies of the same build, so some of them need no shape of their own. */
	bool MayHaveNoShape(EOfficeWorkerSlot Slot) { return Slot == EOfficeWorkerSlot::ArmImplant || Slot == EOfficeWorkerSlot::LegImplant; }

	/** What the body has to show under a part: the living limb shrinks and the sleeve is rolled up. */
	void TestMakesRoom(FAutomationTestBase& Test, const FOfficeWorkerBody& Body, const FOfficeWorkerWearable& Part)
	{
		const USkeletalMesh* Mesh = Body.Mesh.Get();
		Test.TestTrue(FString::Printf(TEXT("%s makes room for %s on every level"), *Body.Name.ToString(), *Part.Name.ToString()),
			Mesh && !Part.MorphOfOthers.IsNone() && HasMorphOnEveryLevel(*Mesh, Part.MorphOfOthers));
	}

	void TestMesh(FAutomationTestBase& Test, const FOfficeWorkerPart& Part, const USkeleton* Skeleton)
	{
		const FString Name = Part.Name.ToString();
		const USkeletalMesh* Mesh = Part.Mesh.LoadSynchronous();
		if (!Test.TestNotNull(Name + TEXT(": a mesh"), Mesh))
		{
			return;
		}
		Test.TestTrue(Name + TEXT(": the skeleton of the mannequin"), Mesh->GetSkeleton() == Skeleton);
		Test.TestEqual(Name + TEXT(": levels of detail"), Mesh->GetLODNum(), Levels);
		const FSkeletalMeshRenderData* Data = Mesh->GetResourceForRendering();
		for (int32 Level = 1; Data && Level < Data->LODRenderData.Num(); ++Level)
		{
			Test.TestTrue(FString::Printf(TEXT("%s: level %d is lighter"), *Name, Level), Data->LODRenderData[Level].GetTotalFaces() < Data->LODRenderData[Level - 1].GetTotalFaces());
			Test.TestTrue(FString::Printf(TEXT("%s: level %d is for smaller sizes"), *Name, Level),
				Mesh->GetLODInfo(Level)->ScreenSize.Default < Mesh->GetLODInfo(Level - 1)->ScreenSize.Default);
		}
		for (const FSkeletalMaterial& Material : Mesh->GetMaterials())
		{
			Test.TestTrue(FString::Printf(TEXT("%s: material %s"), *Name, *Material.MaterialSlotName.ToString()),
				Material.MaterialInterface && Material.MaterialInterface->GetPathName().StartsWith(TEXT("/Game/Characters/")));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersKitContentTest, "TypicalShooter.OfficeWorkers.Kit.Content", OfficeWorkersTest::Flags)
bool FOfficeWorkersKitContentTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersKitContentTest;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::LoadKit();
	if (!TestNotNull(TEXT("The blueprint has a kit"), Kit) || !TestTrue(TEXT("... with bodies"), !Kit->Bodies.IsEmpty()))
	{
		return false;
	}
	const UOfficeWorkerActivity* Activity = OfficeWorkersTest::LoadWorkerClass()->GetDefaultObject<AOfficeWorker>()->GetActivity();
	TestTrue(TEXT("The blueprint has an activity with a clip"), Activity && Activity->Clip);
	for (const FString& Problem : Kit->FindProblems())
	{
		AddError(Problem);
	}
	const USkeletalMesh* First = Kit->Bodies[0].Mesh.LoadSynchronous();
	const USkeleton* Skeleton = First ? First->GetSkeleton() : nullptr;
	TestTrue(TEXT("The skeleton is the mannequin's"), Skeleton && Skeleton->GetName() == TEXT("SK_Mannequin"));
	for (const FOfficeWorkerBody& Body : Kit->Bodies)
	{
		TestMesh(*this, Body, Skeleton);
		const USkeletalMesh* BodyMesh = Body.Mesh.Get();
		TestTrue(Body.Name.ToString() + TEXT(": a socket at the front of its neck implant"), BodyMesh && BodyMesh->FindSocket(Kit->Neck.PortSocket));
	}
	for (const EOfficeWorkerSlot Slot : OfficeWorkersTest::Slots)
	{
		for (const FOfficeWorkerWearable& Part : Kit->GetWearables(Slot))
		{
			TestMesh(*this, Part, Skeleton);
			const USkeletalMesh* Mesh = Part.Mesh.Get();
			for (const FOfficeWorkerBody& Body : Kit->Bodies)
			{
				const bool bNoShape = MayHaveNoShape(Slot) && Mesh && !Mesh->FindMorphTarget(Body.MorphOfOthers);
				TestTrue(FString::Printf(TEXT("%s fits %s on every level"), *Part.Name.ToString(), *Body.Name.ToString()),
					Mesh && (bNoShape || Body.MorphOfOthers.IsNone() || HasMorphOnEveryLevel(*Mesh, Body.MorphOfOthers)));
				if (MayHaveNoShape(Slot))
				{
					TestMakesRoom(*this, Body, Part);
				}
			}
			for (const FOfficeWorkerWearable& Accessory : Kit->Accessories)
			{
				TestTrue(FString::Printf(TEXT("%s lies under %s on every level"), *Part.Name.ToString(), *Accessory.Name.ToString()),
					Slot != EOfficeWorkerSlot::Hair || (Mesh && HasMorphOnEveryLevel(*Mesh, Accessory.MorphOfOthers)));
			}
		}
	}
	return true;
}

/** A crowd where everybody can be told from the others by something big, not by a colour: the carousel of Lust has 36 seats (BossLust L4, L7). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersCrowdTest, "TypicalShooter.OfficeWorkers.Kit.Crowd", OfficeWorkersTest::Flags)
bool FOfficeWorkersCrowdTest::RunTest(const FString& Parameters)
{
	constexpr int32 Seats = 36;
	constexpr int32 Tries = Seats * 2;
	constexpr int32 HairstylesOfBody = 4;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::LoadKit();
	if (!TestNotNull(TEXT("The blueprint has a kit"), Kit))
	{
		return false;
	}
	TArray<FOfficeWorkerLook> Crowd;
	for (int32 Seed = 0; Seed < Tries; ++Seed)
	{
		const FOfficeWorkerLook Look = OfficeWorkerLooks::Pick(*Kit, {}, Seed);
		const bool bSeen = Crowd.ContainsByPredicate([&Look](const FOfficeWorkerLook& Other)
		{
			return Other.Body == Look.Body && Other.Hair == Look.Hair && Other.Beard == Look.Beard && Other.Glasses == Look.Glasses && Other.Accessory == Look.Accessory;
		});
		if (!bSeen)
		{
			Crowd.Add(Look);
		}
	}
	TestTrue(FString::Printf(TEXT("%d different people among %d"), Crowd.Num(), Tries), Crowd.Num() >= Seats);
	TMap<FName, int32> BodiesOf;
	for (const FOfficeWorkerBody& Body : Kit->Bodies)
	{
		++BodiesOf.FindOrAdd(Body.Complexion);
		const int32 Hairstyles = Kit->Hair.FilterByPredicate([Kit, &Body](const FOfficeWorkerWearable& Hair)
		{
			return Hair.Weight > 0.f && Kit->GoTogether(EOfficeWorkerSlot::Body, Body.Name, EOfficeWorkerSlot::Hair, Hair.Name);
		}).Num();
		TestTrue(FString::Printf(TEXT("%s: %d hairstyles to choose from"), *Body.Name.ToString(), Hairstyles), Hairstyles >= HairstylesOfBody);
	}
	for (const FOfficeWorkerComplexion& Complexion : Kit->Complexions)
	{
		TestEqual(Complexion.Name.ToString() + TEXT(": as many bodies as of the others"), BodiesOf.FindRef(Complexion.Name) * Kit->Complexions.Num(), Kit->Bodies.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsDoNotGlowTest, "TypicalShooter.OfficeWorkers.Kit.ImplantsDoNotGlow", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsDoNotGlowTest::RunTest(const FString& Parameters)
{
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::LoadKit();
	if (!TestNotNull(TEXT("The blueprint has a kit"), Kit) || !TestTrue(TEXT("... with neck implants"), !Kit->NeckImplants.IsEmpty()))
	{
		return false;
	}
	TArray<EOfficeWorkerSlot> ImplantSlots = OfficeWorkersTest::ExtraImplantSlots;
	ImplantSlots.Add(EOfficeWorkerSlot::NeckImplant);
	for (const EOfficeWorkerSlot Slot : ImplantSlots)
	{
		for (const FOfficeWorkerWearable& Part : Kit->GetWearables(Slot))
		{
			const USkeletalMesh* Mesh = Part.Mesh.LoadSynchronous();
			for (const FSkeletalMaterial& Material : Mesh ? Mesh->GetMaterials() : TArray<FSkeletalMaterial>())
			{
				float Glow = -1.f;
				TestTrue(Part.Name.ToString() + TEXT(": can glow"), Material.MaterialInterface && Material.MaterialInterface->GetScalarParameterValue(FName(TEXT("Glow")), Glow));
				TestEqual(Part.Name.ToString() + TEXT(": does not glow by itself"), Glow, 0.f);
			}
		}
	}
	return true;
}

#endif
