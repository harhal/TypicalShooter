#include "OfficeWorkers/OfficeWorkerDressing.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "OfficeWorkers/OfficeWorkerKit.h"

namespace OfficeWorkerDressingParts
{
	/** Morphs the worn parts ask of the others. */
	TArray<FName> CollectMorphs(const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look)
	{
		TArray<FName> Morphs;
		for (const EOfficeWorkerSlot Slot : TEnumRange<EOfficeWorkerSlot>())
		{
			const FOfficeWorkerPart* Part = Kit.FindPart(Slot, Look.GetPart(Slot));
			if (Part && !Part->MorphOfOthers.IsNone())
			{
				Morphs.Add(Part->MorphOfOthers);
			}
		}
		return Morphs;
	}

	TMap<FName, FLinearColor> CollectColors(const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look)
	{
		const FOfficeWorkerColorParameters& Names = Kit.ColorParameters;
		TMap<FName, FLinearColor> Colors;
		const FOfficeWorkerComplexion* Complexion = Kit.FindComplexionOf(Look.Body);
		if (Complexion && Complexion->HairColors.IsValidIndex(Look.HairColor))
		{
			Colors.Add(Names.Hair, Complexion->HairColors[Look.HairColor]);
		}
		if (Complexion && Complexion->SkinTones.IsValidIndex(Look.SkinTone))
		{
			Colors.Add(Names.Skin, Complexion->SkinTones[Look.SkinTone]);
		}
		if (Kit.Clothes.IsValidIndex(Look.Clothes))
		{
			const FOfficeWorkerClothes& Clothes = Kit.Clothes[Look.Clothes];
			Colors.Add(Names.Shirt, Clothes.Shirt);
			Colors.Add(Names.Trousers, Clothes.Trousers);
			Colors.Add(Names.SecondLayer, Clothes.SecondLayer);
		}
		return Colors;
	}

	void Paint(USkeletalMeshComponent& Mesh, const TMap<FName, FLinearColor>& Colors)
	{
		for (int32 Index = 0; Index < Mesh.GetNumMaterials(); ++Index)
		{
			if (UMaterialInstanceDynamic* Material = Mesh.CreateDynamicMaterialInstance(Index))
			{
				for (const TPair<FName, FLinearColor>& Color : Colors)
				{
					Material->SetVectorParameterValue(Color.Key, Color.Value);
				}
			}
		}
	}
}

void OfficeWorkerDressing::Dress(const AOfficeWorker& Worker, const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look)
{
	using namespace OfficeWorkerDressingParts;
	const TArray<FName> Morphs = CollectMorphs(Kit, Look);
	const TMap<FName, FLinearColor> Colors = CollectColors(Kit, Look);
	USkeletalMeshComponent* Body = Worker.GetPartMesh(EOfficeWorkerSlot::Body);
	for (const EOfficeWorkerSlot Slot : TEnumRange<EOfficeWorkerSlot>())
	{
		USkeletalMeshComponent* Mesh = Worker.GetPartMesh(Slot);
		const FOfficeWorkerPart* Part = Kit.FindPart(Slot, Look.GetPart(Slot));
		Mesh->EmptyOverrideMaterials();
		Mesh->ClearMorphTargets();
		Mesh->SetSkeletalMeshAsset(Part ? Part->Mesh.LoadSynchronous() : nullptr);
		if (!Mesh->GetSkeletalMeshAsset())
		{
			continue;
		}
		if (Mesh != Body)
		{
			Mesh->SetLeaderPoseComponent(Body);
		}
		// The body takes them too: its hand goes inside a mechanical one, its sleeve is rolled up.
		for (const FName Morph : Morphs)
		{
			Mesh->SetMorphTarget(Morph, 1.f);
		}
		Paint(*Mesh, Colors);
	}
	if (const FOfficeWorkerBody* Part = Kit.FindBody(Look.Body))
	{
		Body->SetRelativeScale3D(FVector(Part->Scale));
	}
}

void OfficeWorkerDressing::LightNeck(const AOfficeWorker& Worker, const UOfficeWorkerKit& Kit, bool bGlows)
{
	Worker.GetPartMesh(EOfficeWorkerSlot::NeckImplant)->SetScalarParameterValueOnMaterials(Kit.Neck.GlowParameter, bGlows ? Kit.Neck.Glow : 0.f);
}
