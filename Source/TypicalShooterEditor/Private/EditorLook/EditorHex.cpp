#include "EditorLook/EditorHex.h"

TArray<FVector2D> EditorHex::GetCorners(const FVector2D& Size, const float Inset)
{
	const FVector2D Centre = Size * 0.5;
	const double Radius = Size.Y * 0.5 - Inset;
	TArray<FVector2D> Corners;
	for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
	{
		const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Corner - 180.0 / 2.0);
		Corners.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}
	return Corners;
}

TPair<FVector2D, FVector2D> EditorHex::GetFaceCorners(const FVector2D& Size, const float Inset, const EHexFace Face)
{
	const TArray<FVector2D> Corners = GetCorners(Size, Inset);
	const int32 First = HexFaces::Wrap(static_cast<int32>(Face) + 1);
	return { Corners[First], Corners[HexFaces::Wrap(First + 1)] };
}

FVector2D EditorHex::GetDirection(const EHexFace Face)
{
	const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * static_cast<int32>(Face));
	return FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
}

TOptional<EHexFace> EditorHex::FindFace(const FVector2D& Size, const FVector2D& Position, const float MiddleShare)
{
	const FVector2D FromCentre = Position - Size * 0.5;
	EHexFace Nearest = EHexFace::Right;
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const EHexFace Face = HexFaces::FromIndex(Index);
		if (FVector2D::DotProduct(FromCentre, GetDirection(Face)) > FVector2D::DotProduct(FromCentre, GetDirection(Nearest)))
		{
			Nearest = Face;
		}
	}
	const double ToFace = Size.Y * 0.5 * UE_SQRT_3 / 2.0;
	const double Way = FVector2D::DotProduct(FromCentre, GetDirection(Nearest));
	return Way <= ToFace && Way > ToFace * MiddleShare ? Nearest : TOptional<EHexFace>();
}
