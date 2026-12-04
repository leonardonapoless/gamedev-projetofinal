using UnrealBuildTool;

public class ProjetoFinalEditor : ModuleRules
{
	public ProjetoFinalEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ProjetoFinal",
			"UnrealEd",
			"BlueprintGraph",
			"Kismet",
			"KismetCompiler",
			"UMG",
			"UMGEditor",
			"Slate",
			"SlateCore",
			"Paper2D",
			"AssetRegistry",
			"AssetTools",
			"Json",
			"JsonUtilities",
			"MovieScene",
			"MovieSceneTracks"
		});
	}
}
