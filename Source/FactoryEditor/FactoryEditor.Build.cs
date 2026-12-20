using UnrealBuildTool;
public class FactoryEditor : ModuleRules
{
    public FactoryEditor(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"WidgetFactory","Core","CoreUObject","Engine","InputCore","UMG","Slate","SlateCore"});
        if (target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] {"UnrealEd","BlueprintGraph","KismetCompiler","UMGEditor","Kismet","MaterialEditor"});
    }
}
