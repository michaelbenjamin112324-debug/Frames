using UnrealBuildTool;

public class Frames : ModuleRules
{
	public Frames(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false; // every file on its own: errors point at the right place
		foreach (string Folder in new string[] { "Game", "Player", "Bots", "Body", "Guns", "Menus", "World" }) { PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, Folder)); }
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "Slate", "SlateCore", "AudioMixer", "CrystalRecoil", "FramesPhysics", "PhysicsCore", "ChaosClothAssetEngine", "ChaosClothAsset", "Chaos" });
	}
}
