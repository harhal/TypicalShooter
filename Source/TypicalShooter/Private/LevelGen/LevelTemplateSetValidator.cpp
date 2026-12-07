#include "LevelGen/LevelTemplateSetValidator.h"

#include "LevelGen/LevelTileTemplate.h"

namespace LevelTemplateSetValidatorDetail
{
	/** Smallest mask among the rotations of Mask: one representative per rotation class. */
	int32 CanonicalMask(const int32 Mask)
	{
		int32 Smallest = Mask;
		for (int32 Steps = 1; Steps < HexFaces::Num; ++Steps)
		{
			Smallest = FMath::Min(Smallest, HexFaces::RotateMask(Mask, Steps));
		}
		return Smallest;
	}

	FString DescribeMask(const int32 Mask)
	{
		TArray<FString> Names;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			if (Mask & (1 << Index))
			{
				Names.Add(StaticEnum<EHexFace>()->GetNameStringByValue(Index));
			}
		}
		return FString::Join(Names, TEXT(", "));
	}
}

namespace LevelTemplateSetValidator
{
	bool CoversPassageMask(const TArray<const ULevelTileTemplate*>& Templates, const int32 Mask)
	{
		for (const ULevelTileTemplate* Template : Templates)
		{
			for (int32 Rotation = 0; Template && Rotation < HexFaces::Num; ++Rotation)
			{
				if (Template->IsRotationAllowed(Rotation) && (Mask & ~Template->GetPassageMask(Rotation)) == 0)
				{
					return true;
				}
			}
		}
		return false;
	}

	bool HasUniversalTemplate(const TArray<const ULevelTileTemplate*>& Templates)
	{
		return Templates.ContainsByPredicate([](const ULevelTileTemplate* Template)
		{
			return Template && (Template->AllowedRotations & HexFaces::AllFaces) != 0
				&& Template->GetPassageMask(0) == HexFaces::AllFaces
				&& !Template->Faces.ContainsByPredicate([](const FLevelTileFace& Face) { return Face.HeightOffset != 0; });
		});
	}

	TArray<FString> Validate(const TArray<const ULevelTileTemplate*>& Templates)
	{
		using namespace LevelTemplateSetValidatorDetail;
		TArray<FString> Problems;
		if (!HasUniversalTemplate(Templates))
		{
			Problems.Add(TEXT("No flat template open on all six faces: matching can get stuck next to raised faces."));
		}
		TSet<int32> Reported;
		for (int32 Mask = 1; Mask <= HexFaces::AllFaces; ++Mask)
		{
			const int32 Canonical = CanonicalMask(Mask);
			if (!Reported.Contains(Canonical) && !CoversPassageMask(Templates, Mask))
			{
				Reported.Add(Canonical);
				Problems.Add(FString::Printf(TEXT("No template (in any allowed rotation) for passages: %s"), *DescribeMask(Mask)));
			}
		}
		return Problems;
	}
}
