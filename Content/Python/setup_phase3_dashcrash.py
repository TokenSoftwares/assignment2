"""
Run from Unreal Editor: Tools -> Execute Python Script

Phase 3 DashCrash integration:
  - Set DashCrash as the gameplay map
  - Place NetDashBoundsVolume in DashCrash for dash clamping
  - Assign BP_NetGameMode to DashCrash
"""

import unreal

DASH_CRASH_MAP = "/Game/Maps/DashCrash"
BP_NET_GAME_MODE = "/Game/Blueprints/BP_NetGameMode"
BOUNDS_VOLUME_CLASS = "/Script/Assignment2.NetDashBoundsVolume"


def set_map_game_mode(map_path: str, game_mode_class):
    if not game_mode_class or not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        return

    unreal.EditorLoadingAndSavingUtils.load_map(map_path)
    editor_subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_subsystem.get_editor_world()
    if not world:
        return

    world_settings = world.get_world_settings()
    world_settings.set_editor_property("default_game_mode", game_mode_class)
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log(f"Set Default GameMode on {map_path}")


def ensure_dash_bounds_volume():
    bounds_class = unreal.load_class(None, BOUNDS_VOLUME_CLASS)
    if not bounds_class:
        unreal.log_error("NetDashBoundsVolume C++ class not found. Rebuild the project first.")
        return

    unreal.EditorLoadingAndSavingUtils.load_map(DASH_CRASH_MAP)
    editor_subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_subsystem.get_editor_world()
    if not world:
        return

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actor_subsystem.get_all_level_actors():
        if actor.get_class().get_name() == "NetDashBoundsVolume":
            unreal.log("NetDashBoundsVolume already exists in DashCrash.")
            unreal.EditorLoadingAndSavingUtils.save_current_level()
            return

    location = unreal.Vector(0.0, 0.0, 120.0)
    volume = actor_subsystem.spawn_actor_from_class(bounds_class, location, unreal.Rotator(0.0, 0.0, 0.0))
    if not volume:
        unreal.log_error("Failed to spawn NetDashBoundsVolume.")
        return

    # Scale to cover the DashCrash play floor (tune in editor if needed).
    volume.set_actor_scale3d(unreal.Vector(18.0, 12.0, 2.0))
    volume.set_actor_label("DashBounds")
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log("Spawned NetDashBoundsVolume in DashCrash (scale 18 x 12). Resize to match your floor.")


def main():
    game_mode_bp = unreal.load_asset(BP_NET_GAME_MODE)
    game_mode_class = None
    if game_mode_bp:
        unreal.BlueprintEditorLibrary.compile_blueprint(game_mode_bp)
        game_mode_class = game_mode_bp.generated_class()

    set_map_game_mode(DASH_CRASH_MAP, game_mode_class)
    ensure_dash_bounds_volume()

    unreal.log("Phase 3 DashCrash setup complete.")
    unreal.log("Gameplay map: /Game/Maps/DashCrash")
    unreal.log("Resize DashBounds volume in DashCrash to match the arena floor.")


if __name__ == "__main__":
    main()
