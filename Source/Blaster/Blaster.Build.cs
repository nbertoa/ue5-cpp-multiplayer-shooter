using UnrealBuildTool;

public class Blaster : ModuleRules	{
	public Blaster(ReadOnlyTargetRules Target) : base(Target) {
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"InputCore", 
			"Niagara", 
			"MultiplayerSessions", 
			"OnlineSubsystem", 
			"OnlineSubsystemSteam" 
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
