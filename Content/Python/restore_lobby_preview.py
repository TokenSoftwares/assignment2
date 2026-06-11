"""
Restore Lobby preview actor as BP_StylizedCharacter (NetLobbyPreviewCharacter).

- Creates /Game/Blueprints/BP_StylizedCharacter if missing
- Replaces level-placed BP_NetAvatar preview with BP_StylizedCharacter
- Tags actor CharAvatar, enables replication
"""

import unreal

LOBBY_MAP = "/Game/Maps/Lobby"
BP_STYLIZED_PATH = "/Game/Blueprints/BP_StylizedCharacter"
BP_NET_AVATAR_PATH = "/Game/Blueprints/BP_NetAvatar"
PREVIEW_PARENT = "/Script/Assignment2.NetLobbyPreviewCharacter"
CHAR_AVATAR_TAG = "CharAvatar"
ACTOR_LABEL = "BP_CharAvatar"


def get_preview_parent_class():
    parent = unreal.load_class(None, PREVIEW_PARENT)
    if not parent:
        unreal.log_error("NetLobbyPreviewCharacter not found. Compile C++ first.")
    return parent


def create_stylized_blueprint(parent_class):
    if unreal.EditorAssetLibrary.does_asset_exist(BP_STYLIZED_PATH):
        blueprint = unreal.load_asset(BP_STYLIZED_PATH)
        unreal.log(f"Already exists: {BP_STYLIZED_PATH}")
        return blueprint

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    blueprint = asset_tools.create_asset(
        "BP_StylizedCharacter",
        "/Game/Blueprints",
        unreal.Blueprint,
        factory,
    )
    unreal.EditorAssetLibrary.save_asset(BP_STYLIZED_PATH)
    unreal.log(f"Created {BP_STYLIZED_PATH}")
    return blueprint


def configure_preview_blueprint(blueprint):
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        generated_class = blueprint.generated_class()
        if not generated_class:
            return

        cdo = unreal.get_default_object(generated_class)

        mesh = cdo.get_editor_property("mesh")
        mesh.set_editor_property("relative_location", unreal.Vector(0.0, 0.0, -96.0))
        mesh.set_editor_property("relative_rotation", unreal.Rotator(0.0, 0.0, 0.0))
        mesh.set_editor_property("collision_enabled", unreal.CollisionEnabled.NO_COLLISION)

        anim_class = unreal.load_class(
            None, "/Game/Mannequin/Character/Mesh/AnimBP_Mannequin.AnimBP_Mannequin_C"
        )
        mannequin = unreal.load_asset("/Game/Mannequin/Character/Mesh/SK_Mannequin")
        if mannequin:
            mesh.set_editor_property("skeletal_mesh_asset", mannequin)
        if anim_class:
            mesh.set_editor_property("anim_class", anim_class)
            mesh.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_BLUEPRINT)

        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
        unreal.log(f"Configured preview defaults on {BP_STYLIZED_PATH}")
    except Exception as exc:
        unreal.log_warning(f"configure_preview_blueprint: {exc}")


def is_lobby_preview_actor(actor):
    if not actor:
        return False

    label = actor.get_actor_label()
    if label == ACTOR_LABEL or "StylizedCharacter" in actor.get_name():
        return True

    tags = actor.tags
    return CHAR_AVATAR_TAG in tags


def replace_lobby_preview_actor(preview_class):
    unreal.EditorLoadingAndSavingUtils.load_map(LOBBY_MAP)

    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not subsystem:
        unreal.log_error("EditorActorSubsystem unavailable.")
        return

    actors = subsystem.get_all_level_actors()
    target = None
    for actor in actors:
        if is_lobby_preview_actor(actor):
            target = actor
            break

    if not target:
        unreal.log_warning("No lobby preview actor found; spawning a new one.")
        location = unreal.Vector(0.0, 0.0, 100.0)
        rotation = unreal.Rotator(0.0, 0.0, 0.0)
        target = subsystem.spawn_actor_from_class(preview_class, location, rotation)

    if not target:
        unreal.log_error("Failed to create lobby preview actor.")
        return

    actor_class = target.get_class()
    actor_class_name = actor_class.get_name() if actor_class else ""
    preview_class_name = preview_class.get_name()

    if actor_class_name != preview_class_name:
        location = target.get_actor_location()
        rotation = target.get_actor_rotation()
        scale = target.get_actor_scale3d()
        subsystem.destroy_actor(target)
        target = subsystem.spawn_actor_from_class(preview_class, location, rotation)
        if target:
            target.set_actor_scale3d(scale)
            unreal.log(f"Replaced lobby preview class -> {preview_class_name}")
    else:
        unreal.log(f"Lobby preview already uses {preview_class_name}")

    target.set_actor_label(ACTOR_LABEL)
    target.tags = [CHAR_AVATAR_TAG]
    target.set_replicates(True)

    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log("Lobby preview actor restored (BP_StylizedCharacter / CharAvatar tag).")


def main():
    parent_class = get_preview_parent_class()
    if not parent_class:
        return

    blueprint = create_stylized_blueprint(parent_class)
    if blueprint:
        configure_preview_blueprint(blueprint)
        preview_class = blueprint.generated_class()
        if preview_class:
            replace_lobby_preview_actor(preview_class)

    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


if __name__ == "__main__":
    main()
