using UnrealBuildTool;
public class NagiEditorTarget : TargetRules {
 public NagiEditorTarget(TargetInfo target) : base(target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("Nagi");
 }
}
