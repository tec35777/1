using UnrealBuildTool;
public class NagiTarget : TargetRules {
 public NagiTarget(TargetInfo target) : base(target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("Nagi");
 }
}
