using UnrealBuildTool;
public class FleetTarget:TargetRules{
 public FleetTarget(TargetInfo Target):base(Target){
 Type=TargetType.Game; DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Fleet");
 }
}
