using UnrealBuildTool;
public class Fleet:ModuleRules{
 public Fleet(ReadOnlyTargetRules Target):base(Target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","SlateCore","InputCore","ProceduralMeshComponent"});
 }
}
