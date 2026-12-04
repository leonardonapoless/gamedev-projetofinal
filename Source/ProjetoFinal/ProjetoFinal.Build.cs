using UnrealBuildTool;

public class ProjetoFinal : ModuleRules
{
	public ProjetoFinal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Paper2D",
			"UMG",
			"Slate",
			"SlateCore",
			"MovieScene",
			"MovieSceneTracks"
		});
	}
}
