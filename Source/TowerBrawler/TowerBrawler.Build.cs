using UnrealBuildTool;

public class TowerBrawler : ModuleRules
{
	public TowerBrawler(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ImageCore",
			"InputCore",
			"EnhancedInput"
		});
	}
}
