#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraph.h"
#include "Engine/Blueprint.h"
#include "K2Node_CustomEvent.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace EnemyBlueprintsTest
{
	TArray<UBlueprint*> All()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
		Registry.GetAssetsByPath(TEXT("/Game/Enemies/Blueprints"), Assets, true);
		TArray<UBlueprint*> Blueprints;
		for (const FAssetData& Asset : Assets)
		{
			if (UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset()))
			{
				Blueprints.Add(Blueprint);
			}
		}
		return Blueprints;
	}

	/** Reading a graph as text through the MCP tools leaves such events behind (Docs/Technical/Tools.md). */
	bool IsLeftover(const UK2Node_CustomEvent& Event)
	{
		return !Event.Pins.ContainsByPredicate([](const UEdGraphPin* Pin) { return !Pin->LinkedTo.IsEmpty(); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBlueprintsStayCleanTest, "TypicalShooter.Enemies.Blueprints.LoadAndCompileClean",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemyBlueprintsStayCleanTest::RunTest(const FString&)
{
	const TArray<UBlueprint*> Blueprints = EnemyBlueprintsTest::All();
	TestFalse(TEXT("There are enemy blueprints"), Blueprints.IsEmpty());
	for (UBlueprint* Blueprint : Blueprints)
	{
		TestFalse(FString::Printf(TEXT("%s asks to be saved after it is loaded"), *Blueprint->GetName()), Blueprint->GetPackage()->IsDirty());
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		TestFalse(FString::Printf(TEXT("%s asks to be saved after it is compiled"), *Blueprint->GetName()), Blueprint->GetPackage()->IsDirty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBlueprintsNoLeftoverEventsTest, "TypicalShooter.Enemies.Blueprints.NoLeftoverEvents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemyBlueprintsNoLeftoverEventsTest::RunTest(const FString&)
{
	for (const UBlueprint* Blueprint : EnemyBlueprintsTest::All())
	{
		TArray<UEdGraph*> Graphs;
		Blueprint->GetAllGraphs(Graphs);
		for (const UEdGraph* Graph : Graphs)
		{
			TArray<UK2Node_CustomEvent*> Events;
			Graph->GetNodesOfClass(Events);
			for (const UK2Node_CustomEvent* Event : Events)
			{
				TestFalse(FString::Printf(TEXT("%s: event %s is connected to nothing"), *Blueprint->GetName(), *Event->CustomFunctionName.ToString()),
					EnemyBlueprintsTest::IsLeftover(*Event));
			}
		}
	}
	return true;
}

#endif
