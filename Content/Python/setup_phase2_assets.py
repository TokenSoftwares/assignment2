"""
Run from Unreal Editor: Tools -> Execute Python Script

Wires Phase 2 assets extracted from Assignment2_Phase2Files.rar:
  - /Game/Mannequin/Animations/AM_Dash
  - /Game/Maps/DashCrash
  - /Game/Blueprints/UMG/W_GameResults (Phase 3 UI; not hooked up here)

Creates IA_Dash, adds it to IMC_Default, and configures BP_NetAvatar.
"""

import unreal

INPUT_ACTIONS_PATH = "/Game/Input/Actions"
IMC_DEFAULT = "/Game/Input/IMC_Default"
DASH_ACTION = f"{INPUT_ACTIONS_PATH}/IA_Dash"
DASH_MONTAGE = "/Game/Mannequin/Animations/AM_Dash"
BP_NET_AVATAR = "/Game/Blueprints/BP_NetAvatar"
BP_NET_GAME_MODE = "/Game/Blueprints/BP_NetGameMode"
DASH_CRASH_MAP = "/Game/Maps/DashCrash"
GAME_MAP = "/Game/Maps/GameMap"


def ensure_dash_input_action():
    if unreal.EditorAssetLibrary.does_asset_exist(DASH_ACTION):
        unreal.log(f"Already exists: {DASH_ACTION}")
        return unreal.load_asset(DASH_ACTION)

    jump_path = f"{INPUT_ACTIONS_PATH}/IA_Jump"
    if not unreal.EditorAssetLibrary.does_asset_exist(jump_path):
        unreal.log_error("IA_Jump not found; create IA_Dash manually.")
        return None

    duplicated = unreal.EditorAssetLibrary.duplicate_asset(jump_path, DASH_ACTION)
    if not duplicated:
        unreal.log_error(f"Failed to duplicate {jump_path} -> {DASH_ACTION}")
        return None

    unreal.EditorAssetLibrary.save_asset(DASH_ACTION)
    dash_action = unreal.load_asset(DASH_ACTION)
    unreal.log(f"Created: {DASH_ACTION}")
    return dash_action


def make_left_shift_key():
    shift_key = unreal.Key()
    shift_key.set_editor_property("key_name", unreal.Name("LeftShift"))
    return shift_key


def add_dash_to_imc(dash_action):
    imc = unreal.load_asset(IMC_DEFAULT)
    if not imc or not dash_action:
        unreal.log_warning("Could not load IMC_Default or IA_Dash.")
        return

    shift_key = make_left_shift_key()
    imc.map_key(dash_action, shift_key)
    unreal.EditorAssetLibrary.save_loaded_asset(imc)
    unreal.log("Added IA_Dash -> Left Shift in IMC_Default.")


def configure_avatar_dash():
    blueprint = unreal.load_asset(BP_NET_AVATAR)
    dash_action = unreal.load_asset(DASH_ACTION)
    dash_montage = unreal.load_asset(DASH_MONTAGE)

    if not blueprint:
        unreal.log_error(f"Missing {BP_NET_AVATAR}. Run setup_phase1_assets.py first.")
        return

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    generated_class = blueprint.generated_class()
    if not generated_class:
        unreal.log_error("Could not compile BP_NetAvatar.")
        return

    cdo = unreal.get_default_object(generated_class)
    if dash_action:
        cdo.set_editor_property("dash_action", dash_action)
    if dash_montage:
        cdo.set_editor_property("dash_montage", dash_montage)

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    unreal.log("Configured BP_NetAvatar dash_action and dash_montage.")


def get_net_game_mode_class():
    blueprint = unreal.load_asset(BP_NET_GAME_MODE)
    if not blueprint:
        unreal.log_warning(f"Missing blueprint: {BP_NET_GAME_MODE}")
        return None

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    game_mode_class = blueprint.generated_class()
    if not game_mode_class:
        unreal.log_warning(f"Could not compile {BP_NET_GAME_MODE}")
        return None

    return game_mode_class


def set_map_game_mode(map_path: str, game_mode_class):
    if not game_mode_class:
        return

    if not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        unreal.log_warning(f"Map not found: {map_path}")
        return

    unreal.EditorLoadingAndSavingUtils.load_map(map_path)
    editor_subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_subsystem.get_editor_world()
    if not world:
        unreal.log_warning(f"Could not get editor world for {map_path}")
        return

    world_settings = world.get_world_settings()
    world_settings.set_editor_property("default_game_mode", game_mode_class)
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log(f"Set Default GameMode on {map_path} -> BP_NetGameMode.")


def main():
    unreal.log("=== Phase 2 asset setup ===")

    dash_action = ensure_dash_input_action()

    try:
        add_dash_to_imc(dash_action)
    except Exception as exc:
        unreal.log_warning(
            f"Could not auto-add IA_Dash to IMC_Default: {exc}. "
            "Add it manually: IMC_Default -> IA_Dash -> Left Shift."
        )

    configure_avatar_dash()

    game_mode_class = get_net_game_mode_class()
    set_map_game_mode(DASH_CRASH_MAP, game_mode_class)
    set_map_game_mode(GAME_MAP, game_mode_class)

    unreal.log("Phase 2 setup complete.")
    unreal.log("Assets:")
    unreal.log(f"  Dash montage: {DASH_MONTAGE}")
    unreal.log(f"  Test map:     {DASH_CRASH_MAP}")
    unreal.log(f"  Results UI:   /Game/Blueprints/UMG/W_GameResults (Phase 3)")


if __name__ == "__main__":
    main()
