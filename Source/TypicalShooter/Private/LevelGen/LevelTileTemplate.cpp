#include "LevelGen/LevelTileTemplate.h"

ULevelTileTemplate::ULevelTileTemplate()
{
	Faces.SetNum(HexFaces::Num);
}

EHexFace ULevelTileTemplate::ToTemplateFace(const EHexFace Face, const int32 Rotation)
{
	return HexFaces::FromIndex(static_cast<int32>(Face) - Rotation);
}

int32 ULevelTileTemplate::GetFaceHeight(const EHexFace Face, const int32 Rotation) const
{
	return GetTemplateFace(ToTemplateFace(Face, Rotation)).HeightOffset;
}

int32 ULevelTileTemplate::GetPassageMask(const int32 Rotation) const
{
	int32 Mask = 0;
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		if (GetTemplateFace(HexFaces::FromIndex(Index)).bCanBePassage)
		{
			Mask |= 1 << Index;
		}
	}
	return HexFaces::RotateMask(Mask, Rotation);
}

bool ULevelTileTemplate::IsRotationAllowed(const int32 Rotation) const
{
	const int32 Step = static_cast<int32>(HexFaces::FromIndex(Rotation));
	return (AllowedRotations & (1 << Step)) != 0;
}

const FLevelTileFace& ULevelTileTemplate::GetTemplateFace(const EHexFace TemplateFace) const
{
	static const FLevelTileFace Default;
	const int32 Index = static_cast<int32>(TemplateFace);
	return Faces.IsValidIndex(Index) ? Faces[Index] : Default;
}
