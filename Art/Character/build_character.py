# Builds the rigged character in Blender and exports it for Unreal.
#
# Reads Source/ (mesh, skeleton, .anim files) and writes FBX files to Saved/CharacterExport:
#   SK_Character.fbx        mesh and skeleton
#   A_Character_<Name>.fbx  one file per animation
#
# How to run, from the project folder:
#   blender --background --factory-startup --python-exit-code 1 --python Art/Character/build_character.py
# Add "-- --preview <folder>" to also render pictures of the animations.

import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Quaternion, Vector

SOURCE = Path(__file__).resolve().parent / "Source"
OUTPUT = Path(__file__).resolve().parents[2] / "Saved" / "CharacterExport"

FPS = 30
CM = 100.0  # The sources are in meters, Unreal uses centimeters.

# Part in the .skel file -> bone. The names match Unreal's mannequin to make retargeting easier.
# The sole has the same joint as the foot, so both follow one bone.
PART_BONES = {
    "pelvis": "pelvis", "torso": "spine_01", "neck": "neck_01", "head": "head",
}
for _s in ("l", "r"):
    PART_BONES |= {
        f"upper_arm_{_s}": f"upperarm_{_s}", f"forearm_{_s}": f"lowerarm_{_s}", f"hand_{_s}": f"hand_{_s}",
        f"index_{_s}": f"index_01_{_s}", f"middle_{_s}": f"middle_01_{_s}", f"ring_{_s}": f"ring_01_{_s}",
        f"little_{_s}": f"pinky_01_{_s}", f"thumb_{_s}": f"thumb_01_{_s}",
        f"thigh_{_s}": f"thigh_{_s}", f"shin_{_s}": f"calf_{_s}", f"foot_{_s}": f"foot_{_s}", f"sole_{_s}": f"foot_{_s}",
    }

# Bones that no part in the .skel file has: name, parent, joint position in meters.
SPINE_02_Z = 1.22
EXTRA_BONES = [
    ("spine_02", "spine_01", (0.0, 0.0, SPINE_02_Z)),
    ("clavicle_l", "spine_02", (0.0, 0.03, 1.40)),
    ("clavicle_r", "spine_02", (0.0, -0.03, 1.40)),
]
NEW_PARENTS = {"neck_01": "spine_02", "upperarm_l": "clavicle_l", "upperarm_r": "clavicle_r"}

# The torso bends between the two spine bones over this height (meters).
TORSO_BLEND = (1.12, 1.32)

# Name, file, whether to ease between the keys. The walk is linear, so the foot on the ground keeps a steady speed.
ANIMATIONS = [("Idle", "idle.anim", True), ("Walk", "walk.anim", False)]


def read_skeleton() -> list[tuple[str, str | None, Vector]]:
    """Bones as (name, parent, joint in cm), parents first."""
    parts = {}
    for line in (SOURCE / "character_model.skel").read_text(encoding="utf-8").splitlines():
        tokens = line.split()
        if tokens and tokens[0] == "part":
            parts[tokens[1]] = (tokens[2], Vector(map(float, tokens[3:6])))

    bones = {}
    for part, (parent, pivot) in parts.items():
        bone = PART_BONES[part]
        if bone not in bones:
            bones[bone] = (NEW_PARENTS.get(bone, "root" if parent == "-" else PART_BONES[parent]), pivot * CM)
    for name, parent, pivot in EXTRA_BONES:
        bones[name] = (parent, Vector(pivot) * CM)

    ordered = [("root", None, Vector())]
    done = {"root"}
    while len(done) <= len(bones):
        ready = [n for n, (p, _) in bones.items() if n not in done and p in done]
        if not ready:
            raise ValueError("the skeleton has a bone without a valid parent")
        for name in ready:
            ordered.append((name, *bones[name]))
            done.add(name)
    return ordered


def bone_tail(name: str, head: Vector, bones) -> Vector:
    """Bones point along the limb. The tail has no effect on the animation."""
    if name == "root":
        return head + Vector((0, 20, 0))  # Points along Y, which gives it no rotation.
    if name.startswith("foot"):
        return head + Vector((15, 0, 0))
    side = 1 if name.endswith("_l") else -1
    if "_01_" in name:  # fingers
        return head + Vector((0, 7 * side, 0))
    if name.startswith("hand"):
        return head + Vector((0, 9 * side, 0))
    follow = {"pelvis": "spine_01", "spine_01": "spine_02", "spine_02": "neck_01", "neck_01": "head"}
    for a, b in (("clavicle", "upperarm"), ("upperarm", "lowerarm"), ("lowerarm", "hand"), ("thigh", "calf"), ("calf", "foot")):
        follow[f"{a}_l"], follow[f"{a}_r"] = f"{b}_l", f"{b}_r"
    if name in follow:
        return next(h for n, _, h in bones if n == follow[name]).copy()
    return head + Vector((0, 0, 20))


def build_armature(bones) -> bpy.types.Object:
    # Unreal skips an armature object with exactly this name. With any other name it would become an extra bone.
    armature = bpy.data.objects.new("Armature", bpy.data.armatures.new("Armature"))
    bpy.context.collection.objects.link(armature)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.mode_set(mode="EDIT")
    for name, parent, head in bones:
        bone = armature.data.edit_bones.new(name)
        bone.head = head
        bone.tail = bone_tail(name, head, bones)
        if parent:
            bone.parent = armature.data.edit_bones[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    return armature


def build_mesh(armature: bpy.types.Object) -> bpy.types.Object:
    bpy.ops.wm.obj_import(filepath=str(SOURCE / "character_model.obj"), forward_axis="Y", up_axis="Z")
    parts = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if {o.name for o in parts} != set(PART_BONES):
        raise ValueError(f"unexpected parts in the mesh: {sorted(o.name for o in parts)}")

    for part in parts:
        part.data.transform(Matrix.Scale(CM, 4) @ part.matrix_world)
        part.matrix_world = Matrix.Identity(4)
        group = part.vertex_groups.new(name=PART_BONES[part.name])
        if part.name != "torso":
            group.add(range(len(part.data.vertices)), 1.0, "REPLACE")
            continue
        upper = part.vertex_groups.new(name="spine_02")
        low, high = (z * CM for z in TORSO_BLEND)
        for v in part.data.vertices:
            weight = min(max((v.co.z - low) / (high - low), 0.0), 1.0)
            if weight < 1:
                group.add([v.index], 1 - weight, "REPLACE")
            if weight > 0:
                upper.add([v.index], weight, "REPLACE")

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    mesh = next(p for p in parts if p.name == "pelvis")
    bpy.context.view_layer.objects.active = mesh
    bpy.ops.object.join()
    mesh.name = mesh.data.name = "SK_Character"

    material = bpy.data.materials.new("Character")
    material.use_nodes = True
    texture = material.node_tree.nodes.new("ShaderNodeTexImage")
    texture.image = bpy.data.images.load(str(SOURCE / "character.png"))
    shader = next(n for n in material.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    material.node_tree.links.new(texture.outputs["Color"], shader.inputs["Base Color"])
    material.node_tree.nodes.active = texture
    mesh.data.materials.clear()
    mesh.data.materials.append(material)

    mesh.parent = armature
    mesh.modifiers.new("Armature", "ARMATURE").object = armature
    return mesh


def read_anim(path: Path):
    """Duration and tracks: bone -> [(time, rotation)], plus the root offsets in cm."""
    duration, keys = 0.0, []
    for line in path.read_text(encoding="utf-8").splitlines():
        tokens = line.split()
        if not tokens or tokens[0].startswith("#") or tokens[0] == "loop":
            continue
        name, values = tokens[0], [float(t) for t in tokens[1:]]
        if name == "duration":
            duration = values[0]
        elif name == "key":
            keys.append((values[0], {}))
        elif name == "copy":
            keys[-1][1].update(next(k for t, k in keys[:-1] if t == values[0]))
        else:
            keys[-1][1][name] = values

    tracks, offsets = {}, []
    for time, values in keys:
        for name, v in values.items():
            if name == "root_offset":
                offsets.append((time, Vector(v) * CM))
            else:
                # X first, then Y, then Z, around the axes of the model.
                q = Matrix.Rotation(math.radians(v[2]), 3, "Z") @ Matrix.Rotation(math.radians(v[1]), 3, "Y") \
                    @ Matrix.Rotation(math.radians(v[0]), 3, "X")
                tracks.setdefault(PART_BONES[name], []).append((time, q.to_quaternion()))
    return duration, tracks, offsets


def sample(track, time: float, ease: bool, blend):
    if time <= track[0][0]:
        return track[0][1].copy()
    for (t0, a), (t1, b) in zip(track, track[1:]):
        if time <= t1:
            alpha = (time - t0) / (t1 - t0)
            return blend(a, b, 0.5 - 0.5 * math.cos(math.pi * alpha) if ease else alpha)
    return track[-1][1].copy()


def lowest_point(mesh: bpy.types.Object) -> float:
    evaluated = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
    return min(v.co.z for v in evaluated.data.vertices)


def build_animation(name: str, path: Path, ease: bool, armature, mesh) -> None:
    duration, tracks, offsets = read_anim(path)
    scene = bpy.context.scene
    scene.frame_start, scene.frame_end = 0, round(duration * FPS)

    armature.animation_data_clear()
    armature.animation_data_create()
    armature.animation_data.action = bpy.data.actions.new(name)
    pose = armature.pose.bones
    for bone in pose:
        bone.rotation_mode = "QUATERNION"

    pelvis_rest = pose["pelvis"].bone.matrix_local.to_3x3().inverted()
    previous: dict[str, Quaternion] = {}
    feet = []
    for frame in range(scene.frame_end + 1):
        scene.frame_set(frame)
        time = frame / FPS
        for bone in pose:
            bone.matrix_basis = Matrix.Identity(4)
            if bone.name in tracks:
                # The .anim rotations are around the model's axes, a pose bone wants its own axes.
                rest = bone.bone.matrix_local.to_quaternion()
                rotation = sample(tracks[bone.name], time, ease, lambda a, b, t: a.slerp(b, t))
                bone.rotation_quaternion = rest.inverted() @ rotation @ rest
            if bone.name in previous:
                bone.rotation_quaternion.make_compatible(previous[bone.name])
            previous[bone.name] = bone.rotation_quaternion.copy()

        # Put the lowest foot on the ground. Otherwise the character floats when its legs are apart.
        offset = sample(offsets, time, ease, lambda a, b, t: a.lerp(b, t)) if offsets else Vector()
        pose["pelvis"].location = pelvis_rest @ offset
        bpy.context.view_layer.update()
        gap = lowest_point(mesh)
        offset.z -= gap
        pose["pelvis"].location = pelvis_rest @ offset
        bpy.context.view_layer.update()
        feet.append((gap, pose["foot_l"].head.x, pose["foot_r"].head.x))

        for bone in pose:
            bone.keyframe_insert("rotation_quaternion", frame=frame)
        pose["pelvis"].keyframe_insert("location", frame=frame)

    # Speed that matches the feet: each leg covers its full swing once per loop.
    stride = max(f[1] for f in feet) - min(f[1] for f in feet)
    print(f"{name}: {scene.frame_end} frames, feet were {min(f[0] for f in feet):.1f} to {max(f[0] for f in feet):.1f} cm "
          f"above the ground, walking speed {2 * stride / duration:.0f} cm/s")


def export_fbx(path: Path, objects, animation: bool) -> None:
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"ARMATURE", "MESH"},
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False,
        bake_anim=animation, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
        bake_anim_simplify_factor=0.0, bake_anim_force_startend_keying=True)


def render_preview(folder: Path, name: str) -> None:
    scene = bpy.context.scene
    camera = scene.camera
    if camera is None:
        camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
        camera.data.type, camera.data.ortho_scale, camera.data.clip_end = "ORTHO", 210, 5000
        scene.collection.objects.link(camera)
        scene.camera = camera
        scene.render.engine = "BLENDER_WORKBENCH"
        scene.display.shading.color_type = "TEXTURE"
        scene.render.resolution_x = scene.render.resolution_y = 400
    for view, direction in (("side", Vector((0, -1, 0))), ("persp", Vector((1, -0.8, 0.6)).normalized())):
        camera.location = Vector((0, 0, 88)) + direction * 1000
        camera.rotation_euler = (-direction).to_track_quat("-Z", "Y").to_euler()
        for i in range(4):
            scene.frame_set(round(scene.frame_end * i / 4))
            scene.render.filepath = str(folder / f"{name}_{view}_{i}.png")
            bpy.ops.render.render(write_still=True)


def main() -> None:
    parser = argparse.ArgumentParser(prog="build_character.py")
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.scale_length = 1 / CM  # One Blender unit is 1 cm, so the FBX needs no scaling in Unreal.
    scene.render.fps = FPS
    OUTPUT.mkdir(parents=True, exist_ok=True)

    armature = build_armature(read_skeleton())
    mesh = build_mesh(armature)
    export_fbx(OUTPUT / "SK_Character.fbx", [armature, mesh], animation=False)
    for name, file, ease in ANIMATIONS:
        build_animation(name, SOURCE / file, ease, armature, mesh)
        export_fbx(OUTPUT / f"A_Character_{name}.fbx", [armature], animation=True)
        if args.preview:
            render_preview(args.preview, name)
    print(f"Exported to {OUTPUT}")


main()
