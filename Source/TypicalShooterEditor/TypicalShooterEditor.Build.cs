using UnrealBuildTool;

public class TypicalShooterEditor : ModuleRules
{
	public TypicalShooterEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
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
			"AssetTools",
			"AssetRegistry",
			"TypicalShooter",
			"HarhalHexagonalGrid"
		});
	}
}
