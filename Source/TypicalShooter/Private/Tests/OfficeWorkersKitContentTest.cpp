// The kit of office workers set by hand in its asset is whole (OfficeWorkers R1-R3, R5, R7, R8).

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
	}
	for (const EOfficeWorkerSlot Slot : OfficeWorkersTest::Slots)
	{
		for (const FOfficeWorkerWearable& Part : Kit->GetWearables(Slot))
		{
			TestMesh(*this, Part, Skeleton);
			const USkeletalMesh* Mesh = Part.Mesh.Get();
			for (const FOfficeWorkerBody& Body : Kit->Bodies)
			{
				TestTrue(FString::Printf(TEXT("%s fits %s on every level"), *Part.Name.ToString(), *Body.Name.ToString()),
					Mesh && (Body.MorphOfOthers.IsNone() || HasMorphOnEveryLevel(*Mesh, Body.MorphOfOthers)));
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

#endif
