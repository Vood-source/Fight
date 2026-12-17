using UnrealBuildTool;
public class FleetEditorTarget:TargetRules{
 public FleetEditorTarget(TargetInfo Target):base(Target){
 Type=TargetType.Editor; DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Fleet");
 }
}
