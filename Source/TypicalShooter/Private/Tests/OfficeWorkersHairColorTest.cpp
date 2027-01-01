// Hair, beards and brows come out in the same colour of the palette (OfficeWorkers R9): the material divides the drawn colour of the
// strands by its TintSource, so that colour has to be the average of the strands this very part is made of.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "OfficeWorkers/OfficeWorkerLooks.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/OfficeWorkersTestKit.h"

namespace OfficeWorkersHairColorTest
{
	struct FDrawnStrands
	{
		TArray64<uint8> Data;
		int64 Width = 0;
		int64 Height = 0;

		bool Read(UTexture& Texture)
		{
			Width = Texture.Source.GetSizeX();
			Height = Texture.Source.GetSizeY();
			return Texture.Source.GetFormat() == TSF_BGRA8 && Texture.Source.GetMipData(Data, 0) && Data.Num() == Width * Height * int64(sizeof(FColor));
		}

		/** Linear, as the material sees it. */
		FLinearColor At(const FVector2f& UV) const
		{
			const int64 X = FMath::Clamp(FMath::FloorToInt64(FMath::Frac(UV.X) * Width), 0, Width - 1);
			const int64 Y = FMath::Clamp(FMath::FloorToInt64(FMath::Frac(UV.Y) * Height), 0, Height - 1);
			return FLinearColor(reinterpret_cast<const FColor*>(Data.GetData())[Y * Width + X]);
		}
	};

	/** How far a part may be from the colour of the palette: a quarter is not seen, brows three times darker are. */
	constexpr float Tolerance = 0.25f;

	/** The drawn colour in the middle of every triangle of a section, without the holes of the cards. */
	FLinearColor AverageDrawn(const FSkeletalMeshLODRenderData& Level, const FSkelMeshRenderSection& Section, const FDrawnStrands& Drawn, float Clip)
	{
		TArray<uint32> Indices;
		Level.MultiSizeIndexContainer.GetIndexBuffer(Indices);
		FLinearColor Sum = FLinearColor::Transparent;
		int32 Count = 0;
		for (uint32 Triangle = 0; Triangle < Section.NumTriangles; ++Triangle)
		{
			FVector2f UV = FVector2f::ZeroVector;
			for (int32 Corner = 0; Corner < 3; ++Corner)
			{
				UV += Level.StaticVertexBuffers.StaticMeshVertexBuffer.GetVertexUV(Indices[Section.BaseIndex + 3 * Triangle + Corner], 0) / 3.f;
			}
			const FLinearColor Color = Drawn.At(UV);
			if (Color.A > Clip)
			{
				Sum += Color;
				++Count;
			}
		}
		return Count > 0 ? Sum / Count : FLinearColor::Transparent;
	}

	/** Looks at the materials of a part that are painted with the hair colour from strands. */
	int32 TestPart(FAutomationTestBase& Test, const FOfficeWorkerPart& Part, FName HairParameter)
	{
		const USkeletalMesh* Mesh = Part.Mesh.LoadSynchronous();
		const FSkeletalMeshLODRenderData* Level = Mesh ? &Mesh->GetResourceForRendering()->LODRenderData[0] : nullptr;
		int32 Found = 0;
		for (int32 Index = 0; Level && Index < Level->RenderSections.Num(); ++Index)
		{
			const FSkelMeshRenderSection& Section = Level->RenderSections[Index];
			const UMaterialInterface* Material = Mesh->GetMaterials()[Section.MaterialIndex].MaterialInterface;
			FLinearColor Source, Tint;
			UTexture* Texture = nullptr;
			if (!Material || !Material->IsMasked() || !Material->GetVectorParameterValue(HairParameter, Tint)
				|| !Material->GetVectorParameterValue(TEXT("TintSource"), Source) || !Material->GetTextureParameterValue(TEXT("BaseColor"), Texture))
			{
				continue;
			}
			FDrawnStrands Drawn;
			if (!Test.TestTrue(TEXT("The strands can be read"), Drawn.Read(*Texture)))
			{
				continue;
			}
			const float Ratio = AverageDrawn(*Level, Section, Drawn, Material->GetOpacityMaskClipValue()).GetLuminance() / Source.GetLuminance();
			Test.TestTrue(FString::Printf(TEXT("%s, %s: %.2f of the palette's colour"), *Part.Name.ToString(), *Material->GetName(), Ratio), FMath::IsNearlyEqual(Ratio, 1.f, Tolerance));
			++Found;
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersHairColorTest, "TypicalShooter.OfficeWorkers.Kit.HairColor", OfficeWorkersTest::Flags)
bool FOfficeWorkersHairColorTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersHairColorTest;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::LoadKit();
	if (!TestNotNull(TEXT("The blueprint has a kit"), Kit))
	{
		return false;
	}
	for (const FOfficeWorkerBody& Body : Kit->Bodies)
	{
		TestEqual(Body.Name.ToString() + TEXT(": has brows"), TestPart(*this, Body, Kit->ColorParameters.Hair), 1);
	}
	for (const EOfficeWorkerSlot Slot : {EOfficeWorkerSlot::Hair, EOfficeWorkerSlot::Beard})
	{
		for (const FOfficeWorkerWearable& Part : Kit->GetWearables(Slot))
		{
			TestTrue(Part.Name.ToString() + TEXT(": made of strands"), TestPart(*this, Part, Kit->ColorParameters.Hair) > 0);
		}
	}
	return true;
}

#endif
