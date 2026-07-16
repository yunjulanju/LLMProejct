using UnrealBuildTool;
using System.Collections.Generic;

public class LLMProejctTarget : TargetRules
{
	public LLMProejctTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LLMProejct");
	}
}
