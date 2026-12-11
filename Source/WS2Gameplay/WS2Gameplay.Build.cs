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
		PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "AudioExtensions", "AnimGraphRuntime", "ImageWrapper", "Json" });
		if (Target.Platform == UnrealTargetPlatform.Win64 || Target.Platform == UnrealTargetPlatform.Android)
		{
			PrivateDependencyModuleNames.Add("OpenSSL");
			PrivateDefinitions.Add("WS2_WITH_RECONNECT_CSPRNG=1");
		}

		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "Launch" });
			AdditionalPropertiesForReceipt.Add("AndroidPlugin", Path.Combine(ModuleDirectory, "Android/WS2StudioSplash_UPL.xml"));
		}
	}
}
