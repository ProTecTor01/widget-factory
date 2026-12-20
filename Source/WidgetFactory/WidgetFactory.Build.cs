using UnrealBuildTool;
public class WidgetFactory : ModuleRules
{
    public WidgetFactory(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","UMG","Slate","SlateCore"});
    }
}
