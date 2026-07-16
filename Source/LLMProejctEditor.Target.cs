using UnrealBuildTool;
using System.Collections.Generic;

public class LLMProejctEditorTarget : TargetRules
{
	public LLMProejctEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LLMProejct");
	}
}
