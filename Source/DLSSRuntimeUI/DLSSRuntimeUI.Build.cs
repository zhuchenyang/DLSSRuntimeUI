using System.IO;
using UnrealBuildTool;

public class DLSSRuntimeUI : ModuleRules
{
	public DLSSRuntimeUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"DeveloperSettings"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"InputCore",
				"Projects"
			}
		);

		string IconsDir = Path.Combine(PluginDirectory, "Resources", "Icons");
		if (Directory.Exists(IconsDir))
		{
			foreach (string IconFile in Directory.GetFiles(IconsDir, "*.png"))
			{
				RuntimeDependencies.Add(IconFile, StagedFileType.NonUFS);
			}
		}
	}
}
