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
			"WS2Core", "WS2UI", "ApplicationCore"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "AudioExtensions", "AnimGraphRuntime", "ImageWrapper", "Json", "RHI" });
		if (Target.Platform == UnrealTargetPlatform.Win64 || Target.Platform == UnrealTargetPlatform.Android)
		{
			PrivateDependencyModuleNames.Add("OpenSSL");
			PrivateDefinitions.Add("WS2_WITH_RECONNECT_CSPRNG=1");
		}

		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			PrivateDependencyModuleNames.Add("Launch");
			AdditionalPropertiesForReceipt.Add("AndroidPlugin", Path.Combine(ModuleDirectory, "Android/WS2StudioSplash_UPL.xml"));
		}

		// Proof and diagnostic-only translation units live in Private/Proof. The shipped
		// game defines UE_BUILD_SHIPPING and must not compile or link them; the editor
		// and development builds keep every check unchanged.
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			SkipSourceDirectories.Add("Private/Proof");
		}
	}
}
