using System.IO;
using UnrealBuildTool;

public class WS2Gameplay : ModuleRules
{
	public WS2Gameplay(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Sockets", "Networking",
			"WS2Core", "WS2UI"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { "AudioExtensions", "AnimGraphRuntime" });

		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			AdditionalPropertiesForReceipt.Add("AndroidPlugin", Path.Combine(ModuleDirectory, "Android/WS2StudioSplash_UPL.xml"));
		}
	}
}
