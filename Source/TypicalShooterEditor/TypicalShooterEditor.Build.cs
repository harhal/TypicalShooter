using System.IO;
using UnrealBuildTool;

public class TypicalShooterEditor : ModuleRules
{
	public TypicalShooterEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "DeveloperSettings", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"UnrealEd",
			"AssetDefinition",
			"PropertyEditor",
			"EditorFramework",
			"InputCore",
			"ToolMenus",
			"Kismet",
			"BlueprintGraph",
			"AssetTools",
			"AssetRegistry",
			"TypicalShooter",
			"GameplayAbilities",
			"GameplayTags",
			"HarhalHexagonalGrid",
			// Behaviour trees built in memory (tests).
			"AIModule",
			"GameplayStateTreeModule",
			"GameplayTasks",
			"PropertyBindingUtils",
			"StateTreeEditorModule",
			"StateTreeModule"
		});

		// Test fixtures of the game module (Tests/*Fixture.h).
		PrivateIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory, "../TypicalShooter/Private")));
	}
}
