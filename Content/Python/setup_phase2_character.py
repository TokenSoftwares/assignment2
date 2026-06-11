"""
Run from Unreal Editor: Tools -> Execute Python Script

Fixes BP_NetAvatar / BP_NetCharacter mesh alignment and AnimBP for Phase 2.
"""

import unreal

BP_NET_AVATAR = "/Game/Blueprints/BP_NetAvatar"
BP_NET_CHARACTER = "/Game/Blueprints/BP_NetCharacter"
MANNEQUIN_MESH = "/Game/Mannequin/Character/Mesh/SK_Mannequin"
ANIM_BP_CLASS = "/Game/Mannequin/Character/Mesh/AnimBP_Mannequin.AnimBP_Mannequin_C"
MESH_OFFSET = unreal.Vector(0.0, 0.0, -97.0)
MESH_ROTATION = unreal.Rotator(0.0, -90.0, 0.0)


def configure_character_blueprint(asset_path: str):
    blueprint = unreal.load_asset(asset_path)
    if not blueprint:
        unreal.log_warning(f"Missing blueprint: {asset_path}")
        return

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    generated_class = blueprint.generated_class()
    if not generated_class:
        unreal.log_warning(f"Could not compile: {asset_path}")
        return

    cdo = unreal.get_default_object(generated_class)
    mesh_component = cdo.get_editor_property("mesh")

    skeletal_mesh = unreal.load_asset(MANNEQUIN_MESH)
    anim_class = unreal.load_class(None, ANIM_BP_CLASS)

    if skeletal_mesh:
        mesh_component.set_editor_property("skeletal_mesh_asset", skeletal_mesh)

    if anim_class:
        mesh_component.set_editor_property("anim_class", anim_class)

    mesh_component.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_BLUEPRINT)
    mesh_component.set_editor_property("relative_location", MESH_OFFSET)
    mesh_component.set_editor_property("relative_rotation", MESH_ROTATION)

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    unreal.log(f"Configured mesh + AnimBP on {asset_path}")


def main():
    unreal.log("=== Phase 2 character mesh setup ===")
    configure_character_blueprint(BP_NET_AVATAR)
    if unreal.EditorAssetLibrary.does_asset_exist(BP_NET_CHARACTER):
        configure_character_blueprint(BP_NET_CHARACTER)
    unreal.log("Done.")


if __name__ == "__main__":
    main()
