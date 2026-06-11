"""
Run from Unreal Editor: Tools -> Execute Python Script
Creates BP_NetAvatar and other Phase 1 blueprints required by the Lobby map.
"""

import unreal

BLUEPRINTS_PATH = "/Game/Blueprints"
MANNEQUIN_MESH = "/Game/Mannequin/Character/Mesh/SK_Mannequin"
ANIM_BP_CLASS = "/Game/Mannequin/Character/Mesh/AnimBP_Mannequin.AnimBP_Mannequin_C"
INPUT_ACTIONS = {
    "jump_action": "/Game/Input/Actions/IA_Jump",
    "move_action": "/Game/Input/Actions/IA_Move",
    "look_action": "/Game/Input/Actions/IA_Look",
    "mouse_look_action": "/Game/Input/Actions/IA_MouseLook",
}
IMC_DEFAULT = "/Game/Input/IMC_Default"
CHAR_CREATION_WIDGET = "/Game/Blueprints/UMG/W_CharCreation"


def get_class(class_name: str):
    return unreal.load_class(None, f"/Script/Assignment2.{class_name}")


def create_blueprint(asset_name: str, parent_class, package_path: str = BLUEPRINTS_PATH):
    asset_path = f"{package_path}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log(f"Already exists: {asset_path}")
        return unreal.load_asset(asset_path)

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    blueprint = asset_tools.create_asset(asset_name, package_path, unreal.Blueprint, factory)
    unreal.EditorAssetLibrary.save_asset(asset_path)
    unreal.log(f"Created: {asset_path}")
    return blueprint


def configure_avatar_blueprint(blueprint):
    try:
        mesh = unreal.load_asset(MANNEQUIN_MESH)
        anim_class = unreal.load_class(None, ANIM_BP_CLASS)
        if not mesh or not anim_class:
            unreal.log_warning("Mannequin assets not found; set mesh manually on BP_NetAvatar.")
            return

        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        generated_class = blueprint.generated_class()
        if not generated_class:
            unreal.log_warning("Could not compile BP_NetAvatar.")
            return

        cdo = unreal.get_default_object(generated_class)
        mesh_component = cdo.get_editor_property("mesh")
        mesh_component.set_editor_property("skeletal_mesh", mesh)
        mesh_component.set_editor_property("anim_class", anim_class)

        for prop_name, asset_path in INPUT_ACTIONS.items():
            action = unreal.load_asset(asset_path)
            if action:
                cdo.set_editor_property(prop_name, action)

        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    except Exception as exc:
        unreal.log_warning(f"configure_avatar_blueprint: {exc}")


def configure_player_controller_blueprint(blueprint):
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        generated_class = blueprint.generated_class()
        if not generated_class:
            return

        cdo = unreal.get_default_object(generated_class)

        widget_class = unreal.load_class(None, CHAR_CREATION_WIDGET + ".W_CharCreation_C")
        if widget_class:
            cdo.set_editor_property("char_creation_widget_class", widget_class)

        imc = unreal.load_asset(IMC_DEFAULT)
        if imc:
            cdo.set_editor_property("default_mapping_contexts", [imc])

        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    except Exception as exc:
        unreal.log_warning(f"configure_player_controller_blueprint: {exc}")


def main():
    net_avatar_class = get_class("NetAvatar")
    net_game_mode_class = get_class("NetGameMode")
    net_lobby_game_mode_class = get_class("NetLobbyGameMode")
    net_player_controller_class = get_class("NetPlayerController")
    net_player_state_class = get_class("NetPlayerState")
    net_game_state_class = get_class("NetGameState")

    if not net_avatar_class:
        unreal.log_error("NetAvatar C++ class not found. Compile the project first.")
        return

    bp_avatar = create_blueprint("BP_NetAvatar", net_avatar_class)
    configure_avatar_blueprint(bp_avatar)

    create_blueprint("BP_NetGameMode", net_game_mode_class)
    create_blueprint("BP_NetLobbyGameMode", net_lobby_game_mode_class)
    bp_pc = create_blueprint("BP_NetPlayerController", net_player_controller_class)
    configure_player_controller_blueprint(bp_pc)
    create_blueprint("BP_NetPlayerState", net_player_state_class)
    create_blueprint("BP_NetGameState", net_game_state_class)

    if not unreal.EditorAssetLibrary.does_asset_exist(f"{BLUEPRINTS_PATH}/BP_NetCharacter"):
        unreal.EditorAssetLibrary.duplicate_asset(
            f"{BLUEPRINTS_PATH}/BP_NetAvatar",
            f"{BLUEPRINTS_PATH}/BP_NetCharacter",
        )

    unreal.EditorAssetLibrary.save_directory(BLUEPRINTS_PATH)
    unreal.log("Phase 1 blueprint setup complete.")


if __name__ == "__main__":
    main()
