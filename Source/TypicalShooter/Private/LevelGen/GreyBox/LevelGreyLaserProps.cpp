#include "LevelGen/GreyBox/LevelGreyLaserProps.h"

namespace LevelGreyLaserPropsImpl
{
	const TCHAR* const Material = TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02");
	constexpr double PostHalf = 25.0;

	/** A post from the floor up to the beam with a foot plate. */
	void AddPost(ALevelGreyBox& Box, TFunctionRef<void(const FVector&, const FVector&)> Add)
	{
		Add(FVector(0.0, 0.0, 5.0), FVector(60.0, 60.0, 5.0));
		Add(FVector(0.0, 0.0, ALevelGreyLaserEmitter::BeamHeight / 2.0), FVector(PostHalf, PostHalf, ALevelGreyLaserEmitter::BeamHeight / 2.0));
	}
}

ALevelGreyLaserEmitter::ALevelGreyLaserEmitter()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(LevelGreyLaserPropsImpl::Material));
}

void ALevelGreyLaserEmitter::BuildGeometry()
{
	using namespace LevelGreyLaserPropsImpl;
	AddPost(*this, [this](const FVector& Centre, const FVector& Half) { AddBox(Centre, Half); });
	// The head with its lens pointing along +X.
	AddBox(FVector(10.0, 0.0, BeamHeight), FVector(45.0, 30.0, 30.0));
	AddBox(FVector(62.0, 0.0, BeamHeight), FVector(8.0, 14.0, 14.0));
}

ALevelGreyLaserCatcher::ALevelGreyLaserCatcher()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(LevelGreyLaserPropsImpl::Material));
}

void ALevelGreyLaserCatcher::BuildGeometry()
{
	using namespace LevelGreyLaserPropsImpl;
	AddPost(*this, [this](const FVector& Centre, const FVector& Half) { AddBox(Centre, Half); });
	// A square frame across the beam, open towards +X.
	const double Beam = ALevelGreyLaserEmitter::BeamHeight;
	const double Frame = 45.0;
	AddBox(FVector(30.0, 0.0, Beam + Frame), FVector(6.0, Frame, 6.0));
	AddBox(FVector(30.0, 0.0, Beam - Frame), FVector(6.0, Frame, 6.0));
	AddBox(FVector(30.0, Frame, Beam), FVector(6.0, 6.0, Frame));
	AddBox(FVector(30.0, -Frame, Beam), FVector(6.0, 6.0, Frame));
	AddBox(FVector(20.0, 0.0, Beam), FVector(4.0, Frame - 6.0, Frame - 6.0));
}
