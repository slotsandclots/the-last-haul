using UnrealBuildTool;
public class LastHaul : ModuleRules
{
    public LastHaul(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new []{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","Json","JsonUtilities"});
    }
}
