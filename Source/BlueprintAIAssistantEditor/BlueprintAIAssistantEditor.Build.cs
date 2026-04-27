// Copyright (c) 2026, Blueprint AI Assistant.

using UnrealBuildTool;

public class BlueprintAIAssistantEditor : ModuleRules
{
	public BlueprintAIAssistantEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"EditorStyle",
			"EditorSubsystem",
			"UnrealEd",
			"ToolMenus",
			"Projects",
			"DeveloperSettings",
			"HTTP",
			"Json",
			"JsonUtilities",
			"BlueprintGraph",
			"Kismet",
			"KismetCompiler",
			"GraphEditor",
			"AssetTools",
			"ContentBrowser",
			"WorkspaceMenuStructure",
			"AssetRegistry",
		});
	}
}
