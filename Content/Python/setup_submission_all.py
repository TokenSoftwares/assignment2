"""
Assignment2 submission setup — run once from Unreal Editor (Tools -> Execute Python Script)
or via command line:

  UnrealEditor Assignment2.uproject -ExecutePythonScript=Content/Python/setup_submission_all.py -Quit -unattended -nosplash -nop4

Runs all phase setup scripts in order and wires DashCrash as the gameplay arena.
"""

import importlib.util
import os
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))

DASH_CRASH = "/Game/Maps/DashCrash"
LOBBY = "/Game/Maps/Lobby"
BP_LOBBY_GM = "/Game/Blueprints/BP_NetLobbyGameMode"
BP_GAME_GM = "/Game/Blueprints/BP_NetGameMode"


def run_script(filename: str):
    path = os.path.join(SCRIPT_DIR, filename)
    if not os.path.isfile(path):
        unreal.log_warning(f"Missing script: {filename}")
        return
    unreal.log(f"=== {filename} ===")
    spec = importlib.util.spec_from_file_location(filename, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    if hasattr(module, "main"):
        try:
            module.main()
        except Exception as exc:
            unreal.log_warning(f"{filename} failed (continuing): {exc}")


def set_map_game_mode(map_path: str, game_mode_blueprint_path: str):
    gm_bp = unreal.load_asset(game_mode_blueprint_path)
    if not gm_bp or not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        unreal.log_warning(f"Could not set gamemode on {map_path}")
        return

    unreal.EditorLoadingAndSavingUtils.load_map(map_path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not world:
        return

    unreal.BlueprintEditorLibrary.compile_blueprint(gm_bp)
    gm_class = gm_bp.generated_class()
    if gm_class:
        world.get_world_settings().set_editor_property("default_game_mode", gm_class)
        unreal.EditorLoadingAndSavingUtils.save_current_level()
        unreal.log(f"Set {game_mode_blueprint_path} on {map_path}")


def main():
    scripts = [
        "setup_phase1_assets.py",
        "reparent_char_creation_widget.py",
        "fix_widget_host_join_bindings.py",
        "restore_lobby_preview.py",
        "fix_lobby_level_blueprint.py",
        "setup_phase2_assets.py",
        "setup_phase2_character.py",
        "setup_phase2_nameplate.py",
        "setup_phase3_assets.py",
        "assign_phase3_widgets.py",
        "setup_phase3_dashcrash.py",
        "fix_lobby_gamemode_defaults.py",
    ]

    for script in scripts:
        run_script(script)

    set_map_game_mode(LOBBY, BP_LOBBY_GM)
    set_map_game_mode(DASH_CRASH, BP_GAME_GM)

    unreal.EditorLoadingAndSavingUtils.load_map(LOBBY)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log("=== Assignment2 submission setup complete ===")
    unreal.log("Gameplay map: DashCrash | Lobby: W_CharCreation Host/Join")


if __name__ == "__main__":
    main()
