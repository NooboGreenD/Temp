using UnrealBuildTool;

public class MedievalVillageEditor : ModuleRules
{
    public MedievalVillageEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "MedievalVillage", "PCG"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "UnrealEd", "AssetRegistry", "AssetTools", "BlueprintGraph", "KismetCompiler",
            "MeshDescription", "StaticMeshDescription", "StructUtils", "Projects", "RenderCore", "RHI"
        });
    }
}
