# Imports the files made by build_character.py into /Game/Character. Existing assets are replaced.
# Runs inside the Unreal editor, see build_character.bat.

import sys
from pathlib import Path

import unreal

ART = Path(__file__).resolve().parent
EXPORT = ART.parents[1] / "Saved" / "CharacterExport"
FOLDER = "/Game/Character"
ANIMATIONS = ["Idle", "Walk"]

library = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def import_file(path: Path, name: str, options=None):
    task = unreal.AssetImportTask()
    task.filename = str(path)
    task.destination_path = FOLDER
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    task.options = options
    tools.import_asset_tasks([task])
    asset = unreal.load_asset(f"{FOLDER}/{name}")
    if asset is None:
        raise RuntimeError(f"{path} was not imported as {FOLDER}/{name}, got {list(task.imported_object_paths)}")
    return asset


def fbx_options(kind, skeleton=None):
    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = kind
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = True
    options.create_physics_asset = False
    options.skeleton = skeleton
    options.import_mesh = kind == unreal.FBXImportType.FBXIT_SKELETAL_MESH
    options.import_animations = not options.import_mesh
    return options


def create_material(texture):
    path = f"{FOLDER}/M_Character"
    if library.does_asset_exist(path):
        material = unreal.load_asset(path)
        unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    else:
        material = tools.create_asset("M_Character", FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    edit = unreal.MaterialEditingLibrary
    color = edit.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 0)
    color.set_editor_property("texture", texture)
    edit.connect_material_property(color, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = edit.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 300)
    roughness.set_editor_property("r", 0.9)
    edit.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    edit.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    edit.recompile_material(material)
    return material


def main():
    texture = import_file(ART / "Source" / "character.png", "T_Character")
    material = create_material(texture)

    mesh = import_file(EXPORT / "SK_Character.fbx", "SK_Character",
                       fbx_options(unreal.FBXImportType.FBXIT_SKELETAL_MESH))
    # Reading a slot gives a copy, so the changed slots have to go into a new list
    slots = []
    for slot in mesh.get_editor_property("materials"):
        slot.set_editor_property("material_interface", material)
        slots.append(slot)
    mesh.set_editor_property("materials", slots)

    skeleton = mesh.get_editor_property("skeleton")
    for name in ANIMATIONS:
        animation = import_file(EXPORT / f"A_Character_{name}.fbx", f"A_Character_{name}",
                                fbx_options(unreal.FBXImportType.FBXIT_ANIMATION, skeleton))
        unreal.log(f"IMPORT {animation.get_name()} {type(animation).__name__} "
                   f"{animation.get_editor_property('sequence_length'):.3f} s, "
                   f"same skeleton: {animation.get_editor_property('skeleton') == skeleton}")

    library.save_directory(FOLDER, only_if_is_dirty=False)

    bounds = mesh.get_bounds()
    unreal.log(f"IMPORT mesh origin {bounds.origin} extent {bounds.box_extent}")
    unreal.log(f"IMPORT assets {[str(a) for a in library.list_assets(FOLDER)]}")


main()
