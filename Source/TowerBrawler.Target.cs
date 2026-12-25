using UnrealBuildTool;
using System.Collections.Generic;

public class TowerBrawlerTarget : TargetRules
{
	public TowerBrawlerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TowerBrawler");
	}
}
