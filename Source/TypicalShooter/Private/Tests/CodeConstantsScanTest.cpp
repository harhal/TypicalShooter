// The search for constants itself, on made-up sources (CodeConstantsScan.h).

#include "Misc/AutomationTest.h"
#include "Tests/CodeConstantsScan.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CodeConstantsScanTest
{
	void Expect(FAutomationTestBase& Test, const TCHAR* What, const TCHAR* Code, const TCHAR* Constants)
	{
		Test.TestEqual(What, FString::Join(CodeConstants::Find(Code), TEXT(" ")), FString(Constants));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeConstantsNumbersTest, "TypicalShooter.CodeStructure.Scan.ConstantNumbers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeConstantsNumbersTest::RunTest(const FString& Parameters)
{
	using CodeConstantsScanTest::Expect;
	Expect(*this, TEXT("Values"), TEXT("float A = 40.f; constexpr int32 B = 12; C(0x1F, 1.5e3, .25f, 1'000);"), TEXT("40.f 12 0x1F 1.5e3 .25f 1'000"));
	Expect(*this, TEXT("Neutral values"), TEXT("int32 A = 0; float B = -1.f; double C = 1.0; D = 0.f;"), TEXT(""));
	Expect(*this, TEXT("Digits of names"), TEXT("int32 Value2D = Vector3f.X;"), TEXT(""));
	Expect(*this, TEXT("Formula numbers"), TEXT("A / 2.0 + 0.5f * B + FMath::Sqrt(3.0); C *= 2; D = 360.0 / N;"), TEXT(""));
	Expect(*this, TEXT("The same numbers as values"), TEXT("float A = 2.f; B(0.5f, 3.0, 360.0);"), TEXT("2.f 0.5f 3.0 360.0"));
	Expect(*this, TEXT("Tuned factors"), TEXT("A * 0.35;"), TEXT("0.35"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeConstantsStringsTest, "TypicalShooter.CodeStructure.Scan.ConstantStrings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeConstantsStringsTest::RunTest(const FString& Parameters)
{
	using CodeConstantsScanTest::Expect;
	Expect(*this, TEXT("Strings"), TEXT("A(TEXT(\"/Game/A.A\")); FName B(\"Mu\\\"zzle\");"), TEXT("\"/Game/A.A\" \"Mu\\\"zzle\""));
	Expect(*this, TEXT("An empty string"), TEXT("A = TEXT(\"\");"), TEXT(""));
	Expect(*this, TEXT("Numbers inside a string are its part"), TEXT("A(TEXT(\"x 40\"));"), TEXT("\"x 40\""));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeConstantsAllowedTest, "TypicalShooter.CodeStructure.Scan.ConstantsAllowed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeConstantsAllowedTest::RunTest(const FString& Parameters)
{
	using CodeConstantsScanTest::Expect;
	Expect(*this, TEXT("Comments"), TEXT("// 40 \"a\"\n/* 50\n60 */ A = B; // it's 70\n"), TEXT(""));
	Expect(*this, TEXT("Includes"), TEXT("#include \"A.h\"\n#if ENGINE > 5\n#endif\n"), TEXT(""));
	Expect(*this, TEXT("Reflection macros"), TEXT("UPROPERTY(meta = (ClampMin = 10, Units = \"cm\"))\nfloat A = 40.f;"), TEXT("40.f"));
	Expect(*this, TEXT("Subobjects of another class"), TEXT(": Super(I.SetDefaultSubobjectClass<UB>(TEXT(\"Body\")))"), TEXT(""));
	Expect(*this, TEXT("Subobjects"), TEXT("A = CreateDefaultSubobject<UB>(TEXT(\"Body\")); C(TEXT(\"D\"));"), TEXT("\"D\""));
	Expect(*this, TEXT("Logs and asserts"), TEXT("UE_LOG(LogA, Log, TEXT(\"%d\"), F(5)); checkf(A, TEXT(\"no\")); B(6);"), TEXT("6"));
	Expect(*this, TEXT("Validation messages"), TEXT("Context.AddError(INVTEXT(\"Needs a mesh\")); C(7);"), TEXT("7"));
	Expect(*this, TEXT("Module names"), TEXT("IMPLEMENT_MODULE(FA, B); IMPLEMENT_PRIMARY_GAME_MODULE(FA, B, \"B\"); C(8);"), TEXT("8"));
	Expect(*this, TEXT("Native tags"), TEXT("UE_DEFINE_GAMEPLAY_TAG(TagA, \"A.B\");"), TEXT(""));
	Expect(*this, TEXT("Console commands"), TEXT("TAutoConsoleVariable<int32> CVarA(TEXT(\"A.B\"), 1, TEXT(\"help\")); C(7);"), TEXT("7"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeConstantsFoldersTest, "TypicalShooter.CodeStructure.Scan.ConstantsPerFolder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeConstantsFoldersTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FMeasures Counts = CodeConstants::CountPerFolder({
		{TEXT("Game/Public/Loot/Rolls/Roll.h"), TEXT("float A = 40.f;")},
		{TEXT("Game/Private/Loot/Rolls/Roll.cpp"), TEXT("B(5, 6);")},
		{TEXT("Game/Private/Loot/Clean.cpp"), TEXT("B(0);")},
		{TEXT("Game/Game.cpp"), TEXT("B(7);")},
		{TEXT("Game/Private/Tests/LootTest.cpp"), TEXT("B(8);")}});
	TestEqual(TEXT("Public and Private of a folder together"), Counts.FindRef(TEXT("Game/Loot/Rolls")), 3);
	TestEqual(TEXT("The module's root"), Counts.FindRef(TEXT("Game")), 1);
	TestEqual(TEXT("No clean folders, no tests"), Counts.Num(), 2);
	return true;
}

#endif
