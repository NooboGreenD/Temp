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
    return set(re.findall(r"(?:SetFormatParameter|SetParameterIfPresent)\(Instance,\s*MedievalVillage::Parameters::(\w+)", text))


def builder_params(text):
    return re.findall(r"\{P::(\w+),\s*EPropertyBagPropertyType::(\w+)", text)


def properties(text):
    return set(re.findall(r"\b(?:bool|int32|float|TSoftObjectPtr<[^>]+>|EVillageSettlementFormat)\s+(\w+)(?:\s*[=;])", text))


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
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "editor_logging.cpp"
        path.write_text(source, encoding="utf-8")
        result = subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-fsyntax-only", str(path)], capture_output=True, text=True)
    check(result.returncode == 0, f"editor logging must be safe with UE_LOG expansion: {result.stderr}")


def main():
    descriptor = json.loads(read(PLUGIN / "MedievalVillage.uplugin"))
    check(descriptor["EngineVersion"] == "5.8.0", "plugin targets Unreal 5.8")
    check(descriptor["CanContainContent"] is True, "plugin supports content")
    check({(m["Name"], m["Type"]) for m in descriptor["Modules"]} == {("MedievalVillage", "Runtime"), ("MedievalVillageEditor", "Editor")}, "runtime/editor modules")
    for dependency in ("PCG", "StructUtils"):
        check(any(p["Name"] == dependency and p["Enabled"] for p in descriptor["Plugins"]), f"{dependency} plugin dependency")
    runtime_build = read(PLUGIN / "Source" / "MedievalVillage" / "MedievalVillage.Build.cs")
    editor_build = read(PLUGIN / "Source" / "MedievalVillageEditor" / "MedievalVillageEditor.Build.cs")
    check("\"PCG\"" in runtime_build, "runtime PCG module dependency")
    check("\"StructUtils\"" in runtime_build and "\"StructUtils\"" in editor_build, "runtime and editor StructUtils module dependencies")
    check("\"MeshDescription\"" in editor_build, "editor mesh module dependency")

    kernel = read(PUBLIC / "MedievalVillageLayout.h")
    types = read(PUBLIC / "MedievalVillageTypes.h")
    pairs = format_pairs(kernel)
    check(len(pairs) == 39, "39 standalone formats")
    check(pairs == reflected_pairs(types), "reflected and standalone format order matches")
    check([int(index) for _, index in pairs] == list(range(39)), "format indices are contiguous and stable")
    check("#include <cmath>" in kernel and "#include \"CoreMinimal.h\"" not in kernel, "standalone kernel is engine-independent")
    check("EFormat::TownDunes" in kernel and "EFormat::TownMushroom" in kernel, "additional town formats exist")
    canonical = read(PUBLIC / "MedievalVillageCanonical.h")
    check("#include \"MedievalVillageCanonical.h\"" in kernel and "BuildCanonicalFeatures" in kernel and "BuildCanonicalFeatures" in canonical, "format-specific infrastructure is included")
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
    check(len(param_list) == 66 and len(graph_params) == 66, "66 unique graph parameters")
    check(graph_params == forwarded(actor_cpp), "Actor forwards exactly the graph parameter set")
    check(graph_params <= all_names, "all graph parameters are named in the shared header")
    for name, kind in param_list:
        pcg_name = name
        if name.startswith("Include"):
            actor_name = "b" + name
        elif name == "UseDefaultMaterials":
            actor_name = "bUseDefaultMaterials"
        else:
            actor_name = name
        check(actor_name in properties(actor), f"Actor property missing: {actor_name}")
        check(pcg_name in properties(settings), f"PCG property missing: {pcg_name}")
        if kind == "SoftObject":
            check(re.search(r"TSoftObjectPtr<UStaticMesh>\s+" + name + r"\b", settings), f"mesh is not a typed soft reference: {name}")
        elif kind == "Bool":
            check(re.search(r"bool\s+" + name + r"\b", settings), f"boolean PCG property missing: {name}")
        elif kind == "Enum":
            check(name == "SettlementFormat", "only the format should be an enum")
    check(len([1 for _, kind in param_list if kind == "SoftObject"]) == 39, "39 optional mesh parameters")
    check(len([1 for _, kind in param_list if kind == "Bool"]) == 14, "14 feature flags")
    check("SetGraphParameter(Name, static_cast<uint64>(Value), StaticEnum<EVillageSettlementFormat>())" in actor_cpp, "enum is forwarded using the UE 5.8 explicit enum API")
    check("Out.LayoutJitter = Actor.LayoutJitter" in actor_cpp and "Out.LayoutJitter = S.LayoutJitter" in element, "jitter is forwarded to both Actor and PCG")
    for name in ("Station", "Crane", "Kiln", "Mast", "FireRedoubt", "Spire", "Mill", "Mine", "Hospital"):
        check(f"Out.b{name}Whole = !Actor.{name}Mesh.IsNull()" in actor_cpp and f"Out.b{name}Whole = !S.{name}Mesh.IsNull()" in element, f"whole mesh flag missing: {name}")
    roles = re.findall(r"case ERole::(\w+):", kernel)
    mesh_roles = set(re.findall(r"case ERole::(\w+):", element.split("FSoftObjectPath ResolveMaterial", 1)[0]))
    material_roles = set(re.findall(r"case ERole::(\w+):", element.split("FSoftObjectPath ResolveMaterial", 1)[1].split("MedievalVillage::Layout::FSettings ToLayoutSettings", 1)[0]))
    check(len(roles) == len(set(roles)) and set(roles) - {"Count"} <= mesh_roles, "all standalone roles resolve to a mesh")
    check(set(roles) - {"Count", "House", "Tower", "Well", "Tree", "Fence"} <= material_roles, "all fallback roles have an explicit material")
    for token in ("UpgradeGraph", "GraphHasRequiredParameters", "IsUpgradeParameter", "AddUserParameters(Missing)", "SaveAsset(Graph)", "GetOutermost()->IsDirty()", "HasConnection(Getter, Param.Name, LayoutNode, Param.Name)", "if (bNewGetter)"):
        check(token in builder, f"additive graph migration missing: {token}")

    for name in ("MeshAttribute", "MaterialAttribute", "RoleAttribute", "ItemSeedAttribute", "DistrictAttribute"):
        check(name in all_names and f"MedievalVillage::Parameters::{name}" in element, f"output attribute missing: {name}")
    for token in ("FPCGMetadataAttribute<FSoftObjectPath>", "FPCGMetadataAttribute<FName>", "FPCGMetadataAttribute<int32>", "FTransform Local", "Local * SourceTransform", "Output.Pin = PCGPinConstants::DefaultOutputLabel", "IsCacheable"):
        check(token in element, f"PCG output contract missing: {token}")
    for token in ("Connect(Graph, LayoutNode", "Connect(Graph, SpawnerNode", "Connect(Graph, GetterNode", "GetUserParametersStruct()->FindPropertyDescByName", "Getter->PropertyGuid = Desc->ID", "Selector->AttributeName = P::MeshAttribute", "Selector->MaterialOverrideAttributes = {P::MaterialAttribute}"):
        check(token in builder, f"graph wiring missing: {token}")
    for token in ("Village.CreateAssets", "OnEditorInitialized", "HasProjectAssets()"):
        check(token in editor_module, f"startup contract missing: {token}")
    for token in ("GenerateVillage", "ClearVillage", "RegenerateVillage", "IsVillageGenerating"):
        check(token in actor and token in actor_cpp, f"Blueprint API missing: {token}")
    check("CallInEditor" in actor and "BlueprintPure" in actor, "Blueprint/editor API is reflected")

    materials = re.findall(r"inline const TCHAR\* (Material\w+) = TEXT\(\"([^\"]+)\"\);", params)
    check(len(materials) == 11, "11 material asset references")
    for name, path in materials:
        check(path.startswith("/Game/MedievalVillage/Materials/") and name in builder, f"material missing in builder: {name}")
    for name in ("FallbackCube", "FallbackCylinder", "FallbackCone", "GraphObject", "BlueprintObject"):
        check(name in params and name in builder, f"project asset not wired: {name}")
    check("FCString::Strcmp" in builder and "!Initialize(Asset)" in builder, "asset safety paths are present")

    doc = ROOT / "docs" / "FORMATS.md"
    if doc.exists():
        contents = read(doc)
        for name, _ in pairs:
            check(f"`{name}`" in contents, f"format missing from documentation: {name}")
    tracked = subprocess.check_output(["git", "ls-files", "--", "*.png"], cwd=ROOT, text=True).splitlines()
    check(len(tracked) == 10, "expected 10 tracked PNG references")
    for path in tracked:
        original = subprocess.check_output(["git", "show", f"HEAD:{path}"], cwd=ROOT)
        check((ROOT / path).read_bytes() == original, f"original PNG changed: {path}")
    print("Integration contract: 39 formats, 66 parameters, 39 meshes, 11 materials, 10 unchanged PNGs; OK")


if __name__ == "__main__":
    try:
        main()
    except (AssertionError, OSError, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
