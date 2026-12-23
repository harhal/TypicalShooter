// The project's settings keep their values in DefaultGame.ini (NoConstantsInCode R11): a class default is neutral, so a value
// missing in the ini would silently be zero in the game.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/DeveloperSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UObjectIterator.h"

namespace ProjectSettingsTest
{
	/** "[section]Key" of every line of the project's DefaultGame.ini. */
	TSet<FString> ReadKeys()
	{
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectConfigDir() / TEXT("DefaultGame.ini")));
		TSet<FString> Keys;
		FString Section;
		for (const FString& Line : Lines)
		{
			FString Key;
			if (Line.StartsWith(TEXT("[")))
			{
				Section = Line.TrimEnd();
			}
			else if (Line.Split(TEXT("="), &Key, nullptr))
			{
				Keys.Add(Section + Key.Replace(TEXT("+"), TEXT("")));
			}
		}
		return Keys;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectSettingsInIniTest, "TypicalShooter.CodeStructure.Settings.ValuesInIni",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FProjectSettingsInIniTest::RunTest(const FString& Parameters)
{
	const TSet<FString> Keys = ProjectSettingsTest::ReadKeys();
	int32 Checked = 0;
	for (const UClass* Class : TObjectRange<UClass>())
	{
		if (!Class->IsChildOf<UDeveloperSettings>() || !Class->GetPathName().StartsWith(TEXT("/Script/TypicalShooter")))
		{
			continue;
		}
		for (const FProperty* Property : TFieldRange<FProperty>(Class, EFieldIteratorFlags::ExcludeSuper))
		{
			if (Property->HasAnyPropertyFlags(CPF_Config))
			{
				++Checked;
				const FString Key = FString::Printf(TEXT("[%s]%s"), *Class->GetPathName(), *Property->GetName());
				TestTrue(Key + TEXT(" is set in DefaultGame.ini"), Keys.Contains(Key));
			}
		}
	}
	TestTrue(TEXT("The project has settings"), Checked > 0);
	return true;
}

#endif
