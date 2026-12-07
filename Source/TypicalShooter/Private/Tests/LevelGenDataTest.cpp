// Tests for level generation data: tile template faces under rotation (LevelGeneration R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Hex/HexFaces.h"
#include "LevelGen/LevelTileTemplate.h"

namespace LevelGenDataTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A ramp rising towards Right; Left is a wall. */
	ULevelTileTemplate* MakeRamp()
	{
		ULevelTileTemplate* Template = NewObject<ULevelTileTemplate>();
		Template->Faces[static_cast<int32>(EHexFace::Right)].HeightOffset = 1;
		Template->Faces[static_cast<int32>(EHexFace::Left)].bCanBePassage = false;
		return Template;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenTemplateRotationTest, "TypicalShooter.LevelGen.Data.TemplateRotation", LevelGenDataTest::Flags)
bool FLevelGenTemplateRotationTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenDataTest;
	const ULevelTileTemplate* Ramp = MakeRamp();
	TestEqual(TEXT("New template has six faces"), Ramp->Faces.Num(), HexFaces::Num);

	TestEqual(TEXT("Unrotated: high side at Right"), Ramp->GetFaceHeight(EHexFace::Right, 0), 1);
	TestEqual(TEXT("Unrotated: Left is low"), Ramp->GetFaceHeight(EHexFace::Left, 0), 0);
	TestEqual(TEXT("Rotated once: high side at BottomRight"), Ramp->GetFaceHeight(EHexFace::BottomRight, 1), 1);
	TestEqual(TEXT("Rotated once: Right is low"), Ramp->GetFaceHeight(EHexFace::Right, 1), 0);
	TestEqual(TEXT("Rotated -1: high side at TopRight"), Ramp->GetFaceHeight(EHexFace::TopRight, -1), 1);
	TestEqual(TEXT("Rotation 7 = rotation 1"), Ramp->GetFaceHeight(EHexFace::BottomRight, 7), 1);

	const int32 AllButLeft = HexFaces::AllFaces & ~HexFaces::Bit(EHexFace::Left);
	TestEqual(TEXT("Unrotated passages: all but Left"), Ramp->GetPassageMask(0), AllButLeft);
	TestEqual(TEXT("Rotated twice: wall moves to TopRight"), Ramp->GetPassageMask(2),
		HexFaces::AllFaces & ~HexFaces::Bit(EHexFace::TopRight));
	TestEqual(TEXT("Passage mask rotates like HexFaces::RotateMask"), Ramp->GetPassageMask(4), HexFaces::RotateMask(AllButLeft, 4));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenAllowedRotationsTest, "TypicalShooter.LevelGen.Data.AllowedRotations", LevelGenDataTest::Flags)
bool FLevelGenAllowedRotationsTest::RunTest(const FString& Parameters)
{
	ULevelTileTemplate* Template = NewObject<ULevelTileTemplate>();
	TestTrue(TEXT("All rotations allowed by default"), Template->IsRotationAllowed(3));

	Template->AllowedRotations = (1 << 0) | (1 << 3);
	TestTrue(TEXT("Rotation 0 allowed"), Template->IsRotationAllowed(0));
	TestTrue(TEXT("Rotation 3 allowed"), Template->IsRotationAllowed(3));
	TestFalse(TEXT("Rotation 1 not allowed"), Template->IsRotationAllowed(1));
	TestTrue(TEXT("Rotation 6 wraps to 0"), Template->IsRotationAllowed(6));
	TestFalse(TEXT("Rotation -1 wraps to 5"), Template->IsRotationAllowed(-1));
	return true;
}

#endif
