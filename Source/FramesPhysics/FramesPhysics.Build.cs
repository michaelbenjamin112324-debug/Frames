using UnrealBuildTool;

// Jolt Physics (MIT, see Jolt/LICENSE.txt) and the few functions the game uses of it. Nothing outside this module sees a Jolt header.
public class FramesPhysics : ModuleRules
{
	public FramesPhysics(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off;
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Off;
		CppCompileWarningSettings.UnsafeTypeCastWarningLevel = WarningLevel.Off;
		PrivateIncludePaths.Add(ModuleDirectory); // Jolt's own files say <Jolt/...>
		PrivateDependencyModuleNames.Add("Core");
	}
}
