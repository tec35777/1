using UnrealBuildTool;
public class Nagi : ModuleRules {
 public Nagi(ReadOnlyTargetRules target) : base(target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"});
 }
}
