#!/usr/bin/env python3
"""Static contract checks for the plugin; this does not replace an Unreal Editor build."""
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLUGIN = ROOT / "Plugins" / "MedievalVillage"
PUBLIC = PLUGIN / "Source" / "MedievalVillage" / "Public"
PRIVATE = PLUGIN / "Source" / "MedievalVillage" / "Private"
EDITOR = PLUGIN / "Source" / "MedievalVillageEditor" / "Private"


def read(path):
    return path.read_text(encoding="utf-8")


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def format_pairs(text):
    enum = re.search(r"enum class EFormat\s*:\s*std::uint8_t\s*\{(.*?)\};", text, re.S)
    if not enum:
        return []
    return re.findall(r"\b(\w+)\s*=\s*(\d+)", enum.group(1))


def reflected_pairs(text):
    enum = re.search(r"enum class EVillageSettlementFormat\s*:\s*uint8\s*\{(.*?)\};", text, re.S)
    if not enum:
        return []
    return re.findall(r"\b(\w+)\s*=\s*(\d+)", enum.group(1))


def declared(text):
    return set(re.findall(r"inline const FName\s+(\w+)\s*=", text))


def forwarded(text):
    return set(re.findall(r"(?:SetFormatParameter|SetParameterIfPresent|SetEnvironmentEnum)\(Instance,\s*MedievalVillage::Parameters::(\w+)", text))


def builder_params(text):
    return re.findall(r"\{P::(\w+),\s*EPropertyBagPropertyType::(\w+)", text)


def properties(text):
    return set(re.findall(r"\b(?:bool|int32|float|TSoftObjectPtr<[^>]+>|EVillage\w+)\s+(\w+)(?:\s*[=;])", text))


def braced_block(text, start):
    # Mask comments and literals so braces inside log messages do not change the nesting.
    masked = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda match: " " * len(match.group()), text, flags=re.S)
    opening = masked.find("{", start)
    if opening < 0:
        return ""
    depth = 0
    for index in range(opening, len(masked)):
        if masked[index] == "{":
            depth += 1
        elif masked[index] == "}":
            depth -= 1
            if depth == 0:
                return text[start:index + 1]
    return ""


def compile_snippet(source, name, message):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / (name + ".cpp")
        path.write_text(source, encoding="utf-8")
        result = subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-fsyntax-only", str(path)], capture_output=True, text=True)
    check(result.returncode == 0, f"{message}: {result.stderr}")


def check_editor_logging(builder):
    match = re.search(r"\bif\s*\(bVerbose\)\s*\{", builder)
    check(match is not None, "asset creation must guard verbose logging")
    block = braced_block(builder, match.start())
    check(bool(block), "asset creation logging block must be closed")
    # UE_LOG expands to multiple statements and ends in a semicolon. Compiling the
    # actual editor block with that shape catches dangling else without needing Unreal.
    source = """
#define TEXT(Value) Value
#define UE_LOG(...) do { } while (false);
struct FLogCategory {};
constexpr FLogCategory LogMedievalVillageAssets{};
enum ELogVerbosity { Log, Error };
namespace P { inline const char* GraphObject = ""; inline const char* BlueprintObject = ""; }
void Check(bool bVerbose, bool bOk) {
""" + block + "\n}\n"
    compile_snippet(source, "editor_logging", "editor logging must be safe with UE_LOG expansion")


def check_editor_api_usage(builder, terrain):
    bit = re.search(r"\bTBitArray<>\s+Active;\s*Active\.SetNum\([^;]+;", terrain)
    check(bit is not None, "Landscape layer mask must initialize TBitArray explicitly")
    pin = re.search(r"\bif\s*\(!Graph->GetInputNode\(\)->GetOutputPin\(Pin\.Label\)\)\s*\{", builder)
    check(pin is not None, "graph input pin creation must check existing pins")
    pin_block = braced_block(builder, pin.start())
    check(bool(pin_block), "graph input pin creation block must be closed")
    check("AddedPin.Label != Pin.Label" in pin_block, "graph input pin creation must check the returned label")
    # These stubs mirror the UE 5.8 signatures; -Werror catches an ignored nodiscard
    # result and the missing SetNum initializer without an Unreal installation.
    source = """
struct FName {
    int Value = 0;
    bool operator!=(const FName& Other) const { return Value != Other.Value; }
};
struct FPCGPinProperties { FName Label; };
struct FInput { [[nodiscard]] const FPCGPinProperties& AddPin(const FPCGPinProperties& Pin) { return Pin; } };
struct FNode { bool GetOutputPin(FName) { return false; } };
struct FGraph { FNode* GetInputNode() { return &Node; } FNode Node; };
template<class = int> struct TBitArray { void SetNum(int, bool) {} };
bool Check(int LayerCount, FGraph* Graph, FInput* Input, const FPCGPinProperties& Pin) {
    bool bChanged = false;
""" + bit.group() + "\n" + pin_block + "\nreturn bChanged;\n}\n"
    compile_snippet(source, "editor_api_usage", "UE 5.8 bit array and nodiscard pin APIs must compile")


def main():
    descriptor = json.loads(read(PLUGIN / "MedievalVillage.uplugin"))
    check(descriptor["EngineVersion"] == "5.8.0", "plugin targets Unreal 5.8")
    check(descriptor["CanContainContent"] is True, "plugin supports content")
    check({(m["Name"], m["Type"]) for m in descriptor["Modules"]} == {("MedievalVillage", "Runtime"), ("MedievalVillageEditor", "Editor")}, "runtime/editor modules")
    check(any(p["Name"] == "PCG" and p["Enabled"] for p in descriptor["Plugins"]), "PCG plugin dependency")
    check(not any(p["Name"] == "StructUtils" for p in descriptor["Plugins"]), "deprecated StructUtils plugin must not be a dependency")
    runtime_build = read(PLUGIN / "Source" / "MedievalVillage" / "MedievalVillage.Build.cs")
    editor_build = read(PLUGIN / "Source" / "MedievalVillageEditor" / "MedievalVillageEditor.Build.cs")
    check("\"PCG\"" in runtime_build, "runtime PCG module dependency")
    check("\"CoreUObject\"" in runtime_build and "\"CoreUObject\"" in editor_build, "PropertyBag is provided by CoreUObject in UE 5.8")
    check("\"StructUtils\"" not in runtime_build and "\"StructUtils\"" not in editor_build, "deprecated StructUtils module must not be a dependency")
    check('#include "StructUtils/PropertyBag.h"' in read(PRIVATE / "MedievalVillageActor.cpp") and '#include "StructUtils/PropertyBag.h"' in read(EDITOR / "MedievalVillageAssetBuilder.cpp"), "PropertyBag header remains explicitly included from CoreUObject")
    check("\"MeshDescription\"" in editor_build, "editor mesh module dependency")

    kernel = read(PUBLIC / "MedievalVillageLayout.h")
    types = read(PUBLIC / "MedievalVillageTypes.h")
    pairs = format_pairs(kernel)
    check(len(pairs) == 41, "41 standalone formats")
    check(pairs == reflected_pairs(types), "reflected and standalone format order matches")
    check([int(index) for _, index in pairs] == list(range(41)), "format indices are contiguous and stable")
    check("#include <cmath>" in kernel and "#include \"CoreMinimal.h\"" not in kernel, "standalone kernel is engine-independent")
    check("EFormat::TownDunes" in kernel and "EFormat::TownMushroom" in kernel, "additional town formats exist")
    canonical = read(PUBLIC / "MedievalVillageCanonical.h")
    large_city = read(PUBLIC / "MedievalVillageLargeCity.h")
    check("#include \"MedievalVillageCanonical.h\"" in kernel and "BuildCanonicalFeatures" in kernel and "BuildCanonicalFeatures" in canonical, "format-specific infrastructure is included")
    check("#include \"MedievalVillageLargeCity.h\"" in kernel and "BuildLargeCity(S, Emit)" in kernel and "BuildLargeCity(const FSettings& S" in large_city, "large city generator is included")
    for name in ("CityWaltConcentric", "CityPristanFan"):
        check(f"{name} = " in kernel and f"{name} = " in types, f"large city format missing: {name}")
    for token in ("LargeCityRadius = 337500", "LargeCityHouseLimit = 2400", "LargeCityThreshold = 112500", "HarborCanalWidth", "LargeSlot", "LargeCityZone", "HarborGridCount", "WaltAspect"):
        check(token in kernel or token in large_city, f"large city scale contract missing: {token}")
    for name in ("TownKapishcheRing", "TownKapishcheCamps", "TownDunesCaravan", "TownLowlandsBoiling", "TownBaronyCastle", "TownBaronyCove", "TownSteppeRing", "VillageSteppeFort", "VillageMarshPump", "CityOkoCathedral", "CityCrossingDyuker", "TownCrossingFerry", "CityCapitalVertical", "TownGovernorate", "CityGovernorateFactory", "VillageSteppeMill"):
        check(f"EFormat::{name}" in canonical or name == "VillageSteppeMill" and "EFormat::VillageSteppeMill" in canonical, f"canonical format missing: {name}")

    params = read(PUBLIC / "MedievalVillageParameters.h")
    actor = read(PUBLIC / "MedievalVillageActor.h")
    settings = read(PUBLIC / "PCGMedievalVillageSettings.h")
    actor_cpp = read(PRIVATE / "MedievalVillageActor.cpp")
    builder = read(EDITOR / "MedievalVillageAssetBuilder.cpp")
    check_editor_logging(builder)
    element = read(PRIVATE / "PCGMedievalVillageSettings.cpp")
    editor_module = read(EDITOR / "MedievalVillageEditorModule.cpp")
    param_list = builder_params(builder)
    graph_params = {name for name, _ in param_list}
    all_names = declared(params)
    check(len(param_list) == 122 and len(graph_params) == 122, "122 unique graph parameters")
    check(graph_params == forwarded(actor_cpp), "Actor forwards exactly the graph parameter set")
    check(graph_params <= all_names, "all graph parameters are named in the shared header")
    for name, kind in param_list:
        pcg_name = name
        actor_name = name if name in properties(actor) else "b" + name
        check(actor_name in properties(actor), f"Actor property missing: {actor_name}")
        check(pcg_name in properties(settings), f"PCG property missing: {pcg_name}")
        if kind == "SoftObject":
            kind_name = "ALandscape" if name == "LandscapeActor" else "UStaticMesh"
            check(re.search(r"TSoftObjectPtr<" + kind_name + r">\s+" + name + r"\b", settings), f"mesh or landscape is not a typed soft reference: {name}")
        elif kind == "Bool":
            check(re.search(r"bool\s+" + name + r"\b", settings), f"boolean PCG property missing: {name}")
        elif kind == "Enum":
            check(name == "SettlementFormat" or name in {"LandscapeMode", "DeformationMode", "ArchitectureStyle"} or name.startswith("DistrictType"), f"unknown enum: {name}")
    check(len([1 for name, kind in param_list if kind == "SoftObject" and name != "LandscapeActor"]) == 53, "53 optional mesh parameters")
    check(len([1 for _, kind in param_list if kind == "SoftObject"]) == 54, "54 typed soft references including Landscape")
    check(len([1 for _, kind in param_list if kind == "Bool"]) == 31, "31 feature flags")
    check("SetGraphParameter(Name, static_cast<uint64>(Value), StaticEnum<EVillageSettlementFormat>())" in actor_cpp, "enum is forwarded using the UE 5.8 explicit enum API")
    check("Out.LayoutJitter = Actor.LayoutJitter" in actor_cpp and "Out.LayoutJitter = S.LayoutJitter" in element, "jitter is forwarded to both Actor and PCG")
    check("ClampMax = \"2400\"" in actor and "ClampMax = \"2400\"" in settings, "large city house limit is exposed in Actor and PCG")
    check("UIMax = \"100000\"" in actor and "UIMax = \"100000\"" in settings, "1 km radius is exposed in Actor and PCG")
    check("IsWaltLarge(Safe.Format)" in actor_cpp and "IsPristan(Safe.Format)" in actor_cpp, "large city landmark bounds are wired")
    for token in ("LargeCityZone(Layout, Item.Location)", "case ERole::DistrictGround", "S.MetalMaterial", "S.PlasterMaterial", "S.RoofMaterial", "S.WoodMaterial"):
        check(token in element, f"large city palette wiring missing: {token}")
    for name in ("Station", "Crane", "Kiln", "Mast", "FireRedoubt", "Spire", "Mill", "Mine", "Hospital"):
        check(f"Out.b{name}Whole = !Actor.{name}Mesh.IsNull()" in actor_cpp and f"Out.b{name}Whole = !S.{name}Mesh.IsNull()" in element, f"whole mesh flag missing: {name}")
    roles = re.findall(r"case ERole::(\w+):", kernel)
    mesh_roles = set(re.findall(r"case ERole::(\w+):", element.split("FSoftObjectPath ResolveMaterial", 1)[0]))
    material_roles = set(re.findall(r"case ERole::(\w+):", element.split("FSoftObjectPath ResolveMaterial", 1)[1].split("MedievalVillage::Layout::FSettings ToLayoutSettings", 1)[0]))
    check(len(roles) == len(set(roles)) and set(roles) - {"Count"} <= mesh_roles, "all standalone roles resolve to a mesh")
    check(set(roles) - {"Count", "House", "Tower", "Well", "Tree", "Fence"} <= material_roles, "all fallback roles have an explicit material")
    for token in ("UpgradeGraph", "GraphHasRequiredParameters", "IsUpgradeParameter", "AddUserParameters(Missing)", "SaveAsset(Graph)", "GetOutermost()->IsDirty()", "HasConnection(Getter, Param.Name, LayoutNode, Param.Name)", "if (bNewGetter)"):
        check(token in builder, f"additive graph migration missing: {token}")

    for name in ("MeshAttribute", "MaterialAttribute", "RoleAttribute", "ItemSeedAttribute", "DistrictAttribute", "HouseIndexAttribute", "HouseVariantAttribute", "ArchitectureAttribute", "DistrictTypeAttribute", "SplineGeneratedAttribute"):
        check(name in all_names and f"MedievalVillage::Parameters::{name}" in element, f"output attribute missing: {name}")
    for token in ("FPCGMetadataAttribute<FSoftObjectPath>", "FPCGMetadataAttribute<FName>", "FPCGMetadataAttribute<int32>", "FTransform Local", "Local * SourceTransform", "Output.Pin = PCGPinConstants::DefaultOutputLabel", "IsCacheable"):
        check(token in element, f"PCG output contract missing: {token}")
    for token in ("Connect(Graph, LayoutNode", "Connect(Graph, SpawnerNode", "Connect(Graph, GetterNode", "GetUserParametersStruct()->FindPropertyDescByName", "Getter->PropertyGuid = Desc->ID", "Selector->AttributeName = P::MeshAttribute", "Selector->MaterialOverrideAttributes = {P::MaterialAttribute}", "ConfigureInputPins", "Input->AddPin(Pin)"):
        check(token in builder, f"graph wiring missing: {token}")
    for token in ("Village.CreateAssets", "OnEditorInitialized", "HasProjectAssets()"):
        check(token in editor_module, f"startup contract missing: {token}")
    for token in ("GenerateVillage", "ClearVillage", "RegenerateVillage", "IsVillageGenerating"):
        check(token in actor and token in actor_cpp, f"Blueprint API missing: {token}")
    check("CallInEditor" in actor and "BlueprintPure" in actor, "Blueprint/editor API is reflected")
    for name in ("StreetSpline", "StreetSpline2", "StreetSpline3", "StreamSpline", "ApplyLandscapeDeformation", "bAutoDeformLandscape"):
        check(name in actor and name in actor_cpp, f"editor environment API missing: {name}")
    for token in ("GetOnSplineChanged", "ReadSpline", "ReadPolyline", "GetInputsByPin", "SampleLayoutHeight", "ProjectTerrain", "FQuat::FindBetweenNormals", "ResolveMesh(*Settings, Item, bCustomMesh)"):
        check(token in element or token in actor_cpp, f"environment wiring missing: {token}")
    mesh = read(PUBLIC / "MedievalVillageMesh.h")
    check("StaticMesh->GetBounds()" in mesh and "Reference.LoadSynchronous()" in mesh, "wall and road geometry comes from local StaticMesh bounds")
    check("MedievalVillage::Mesh::ReadModules(Actor.CityWallMesh, Actor.WallMesh, Actor.RoadMesh, Out)" in actor_cpp and "MedievalVillage::Mesh::ReadModules(S.CityWallMesh, S.WallMesh, S.RoadMesh, Out)" in element, "Actor and PCG share the same mesh geometry")
    for token in ("Item.Role == ERole::CityWall && Layout.bCityWallMeshCustom", "Item.Role == ERole::Platform) && Layout.bRoadMeshCustom", "BoundsMin[Index] = Origin - Extent", "BoundsMax[Index] = Origin + Extent", "!Settings->CityWallMesh.IsNull() || !Settings->WallMesh.IsNull() || !Settings->RoadMesh.IsNull()"):
        check(token in element, f"PCG module bounds and thread safety missing: {token}")
    check("Spawner->bApplyMeshBoundsToPoints = true" in builder, "the graph spawner retains mesh bounds")
    terrain = read(PRIVATE / "MedievalVillageTerrain.cpp")
    check_editor_api_usage(builder, terrain)
    for token in ("FScopedTransaction", "CreateLayer", "GetHeightDataFast", "SetHeightData", "RequestLayersContentUpdateForceAll", "SelectiveRenderEditLayersHeightmaps", "GetNumberOfSplineSegments", "IsClosedLoop"):
        check(token in terrain, f"Landscape and spline API missing: {token}")
    check("\"Landscape\"" in runtime_build and "\"Landscape\"" in editor_build, "Landscape module dependency")

    materials = re.findall(r"inline const TCHAR\* (Material\w+) = TEXT\(\"([^\"]+)\"\);", params)
    check(len(materials) == 15, "15 material asset references")
    for name, path in materials:
        check(path.startswith("/Game/MedievalVillage/Materials/") and name in builder, f"material missing in builder: {name}")
    for name in ("FallbackCube", "FallbackCylinder", "FallbackCone", "GraphObject", "BlueprintObject"):
        check(name in params and name in builder, f"project asset not wired: {name}")
    geometry = read(PUBLIC / "MedievalVillageGeometry.h")
    primitive = read(EDITOR / "MedievalVillagePrimitiveBuilder.cpp")
    mesh_enum = re.search(r"enum class EMesh\s*:\s*std::uint8_t\s*\{(.*?)\};", geometry, re.S)
    check(mesh_enum is not None and len(re.findall(r"\b[A-Za-z_]\w*\b", mesh_enum.group(1))) - 1 == 68, "68 generated architecture meshes")
    for token in ("ArchitectureMeshPath", "BuildArchitecture", "GeometryMaterials", "EMesh::Count", "EMaterial::Count"):
        check(token in builder or token in primitive or token in params, f"architecture asset pipeline missing: {token}")
    for token in ("GetPolygonGroupMaterialSlotNames", "SetStaticMaterials", "CTF_UseComplexAsSimple", "ReverseAllPolygonFacing", "ComputeTangentsAndNormals", "PrimaryMaterial(Type)", "for (int Index : Order)"):
        check(token in primitive, f"architecture mesh construction missing: {token}")
    for token in ("ArchitectureMeshFor", "ArchitectureName", "Geometry::Bounds", "Item.Architecture", "ArchitectureStyle", "IncludeInteriors", "IncludeStreetDetails"):
        check(token in element or token in kernel or token in params, f"architecture PCG wiring missing: {token}")
    check("Out.bInteriors = Actor.bIncludeInteriors" in actor_cpp and "Out.bInteriors = S.IncludeInteriors" in element, "interiors forwarded to Actor and PCG")
    check("Out.bStreetDetails = Actor.bIncludeStreetDetails" in actor_cpp and "Out.bStreetDetails = S.IncludeStreetDetails" in element, "street details forwarded to Actor and PCG")
    check("Out.bWallMeshCustom = !Actor.WallMesh.IsNull()" in actor_cpp and "Out.bWallMeshCustom = !S.WallMesh.IsNull()" in element, "custom wall replacement is forwarded")
    for token in ("if (!S.UseDefaultMaterials || bCustomMesh)", "Generated != EMesh::Count && Mesh == ArchitecturePath(Generated)", "ResolveMaterial(*Settings, Layout, Item, Mesh, bCustomMesh)", "if (!S.RoofMesh.IsNull()) return PickMesh(S.RoofMesh, S.DefaultCubeMesh, bCustom)", "ExplicitMaterial(MaterialReference(S, Primary), Primary)", "ArchitectureMaterialPath(Type)"):
        check(token in element, f"generated and legacy material fallback contract missing: {token}")
    check("Name == P::IncludeInteriors" in builder and "Name == P::IncludeStreetDetails" in builder and "Name == P::ArchitectureStyle" in builder, "architecture parameters migrate existing graphs")
    for name in ("SettlementDensity", "DetailDensity", "IncludeCourtyards", "IncludeStreetFurniture", "IncludeInteriorClutter", "IncludeRoofDetails"):
        check(f"Name == P::{name}" in builder, f"dressing parameter migrates existing graphs: {name}")
    for name in ("SettlementDensity", "DetailDensity"):
        check(f"SetDefault(Graph, P::{name}, 1.0f)" in builder, f"density has a nonzero graph default: {name}")
    for name in ("IncludeCourtyards", "IncludeStreetFurniture", "IncludeInteriorClutter", "IncludeRoofDetails"):
        check(f"bool b{name} = true" in actor and f"bool {name} = true" in settings, f"dressing switch defaults to enabled: {name}")
    dressing = read(PUBLIC / "MedievalVillageDressing.h")
    for token in ("BuildDressing(S, Items)", "MedievalVillageDressing.h", "CollectRoads", "PathBlocked", "HouseAnchor", "FDressingGrid", "bYardDressing", "bDressingFromSpline", "bDressingFromPlaza"):
        check(token in kernel or token in dressing, f"dressing and clearance wiring missing: {token}")
    for name in ("SettlementDensity", "DetailDensity", "IncludeCourtyards", "IncludeStreetFurniture", "IncludeInteriorClutter", "IncludeRoofDetails"):
        check(f"Out.{name if name in {'SettlementDensity', 'DetailDensity'} else 'b' + name[7:]} = " in actor_cpp and f"Out.{name if name in {'SettlementDensity', 'DetailDensity'} else 'b' + name[7:]} = " in element, f"dressing parameter forwarded to Actor and PCG: {name}")
    check("Out.bRoofMeshCustom = !Actor.RoofMesh.IsNull()" in actor_cpp and "Out.bRoofMeshCustom = !S.RoofMesh.IsNull()" in element, "custom roof panels suppress generated roof dressing")
    for name in ("Shed", "FencePanel", "Planter", "Garden", "WoodPile", "Cart", "MarketGoods", "Fountain", "Bollard", "NoticeBoard", "HayBale", "Sack", "Shelf", "Rug", "Pottery", "RoofDormer", "RoofVent", "WallTorch", "Curb"):
        check(f"case EMesh::{name}:" in geometry and f"EMesh::{name}" in element, f"dressing mesh wired to PCG: {name}")
    check("FCString::Strcmp" in builder and "!Initialize(Asset)" in builder, "asset safety paths are present")

    doc = ROOT / "docs" / "FORMATS.md"
    if doc.exists():
        contents = read(doc)
        for name, _ in pairs:
            check(f"`{name}`" in contents, f"format missing from documentation: {name}")
    tracked = subprocess.check_output(
        ["git", "-c", "core.quotepath=false", "ls-files", "--", "*.png"], cwd=ROOT, text=True
    ).splitlines()
    # 10 cradle continuity references plus the 2 Ref test map previews.
    check(len(tracked) == 12, "expected 12 tracked PNG references")
    for path in tracked:
        original = subprocess.check_output(["git", "show", f"HEAD:{path}"], cwd=ROOT)
        check((ROOT / path).read_bytes() == original, f"original PNG changed: {path}")
    print("Integration contract: 41 formats, 122 parameters, 53 optional meshes, 68 generated meshes, 15 materials, 12 unchanged PNGs; OK")


if __name__ == "__main__":
    try:
        main()
    except (AssertionError, OSError, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
