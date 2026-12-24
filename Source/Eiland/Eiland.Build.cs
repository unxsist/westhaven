using UnrealBuildTool;

public class Eiland : ModuleRules
{
    public Eiland(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Our own small one: the shared one of the engine takes 2.4 GB in every compiler, this one 1.2.
        PrivatePCHHeaderFile = "EilandPCH.h";
        PrivateIncludePaths.Add(ModuleDirectory);      // or the compiler does not find it
        // Every file has its own small helpers with short names.
        bUseUnity = false;
        // Two parts of the game may use the same short name (a class member of one, a local of the other): worth a word, not a stop.
        CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Warning;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "AudioMixer", "AudioMixerCore", "EnhancedInput", "InputCore", "ProceduralMeshComponent", "RHI", "RenderCore", "MeshDescription", "StaticMeshDescription", "AssetRegistry", "ImageCore", "Slate", "SlateCore", "ApplicationCore", "Sockets"
        });
    }
}
