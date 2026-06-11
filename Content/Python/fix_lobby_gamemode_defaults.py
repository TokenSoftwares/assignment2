"""Set BP_NetLobbyGameMode and BP_NetGameMode default classes."""

import unreal

DASH_CRASH = "/Game/Maps/DashCrash"
LOBBY = "/Game/Maps/Lobby"


def set_class_property(blueprint, property_name, class_path):
    cls = unreal.load_class(None, class_path)
    if not cls:
        unreal.log_warning(f"Class not found: {class_path}")
        return
    generated = blueprint.generated_class()
    if not generated:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        generated = blueprint.generated_class()
    if generated:
        cdo = unreal.get_default_object(generated)
        cdo.set_editor_property(property_name, cls)
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        unreal.EditorAssetLibrary.save_loaded_asset(blueprint)


def set_map_game_mode(map_path: str, game_mode_class):
    if not game_mode_class or not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        return

    unreal.EditorLoadingAndSavingUtils.load_map(map_path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not world:
        return

    world.get_world_settings().set_editor_property("default_game_mode", game_mode_class)
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log(f"Set Default GameMode on {map_path}")


def main():
    lobby_gm = unreal.load_asset("/Game/Blueprints/BP_NetLobbyGameMode")
    game_gm = unreal.load_asset("/Game/Blueprints/BP_NetGameMode")

    if lobby_gm:
        set_class_property(lobby_gm, "player_controller_class", "/Game/Blueprints/BP_NetPlayerController.BP_NetPlayerController_C")
        unreal.log("Configured BP_NetLobbyGameMode")

    if game_gm:
        set_class_property(game_gm, "default_pawn_class", "/Game/Blueprints/BP_NetAvatar.BP_NetAvatar_C")
        set_class_property(game_gm, "player_controller_class", "/Game/Blueprints/BP_NetPlayerController.BP_NetPlayerController_C")
        set_class_property(game_gm, "player_state_class", "/Game/Blueprints/BP_NetPlayerState.BP_NetPlayerState_C")
        set_class_property(game_gm, "game_state_class", "/Game/Blueprints/BP_NetGameState.BP_NetGameState_C")
        unreal.log("Configured BP_NetGameMode")

    if lobby_gm:
        unreal.BlueprintEditorLibrary.compile_blueprint(lobby_gm)
        set_map_game_mode(LOBBY, lobby_gm.generated_class())

    if game_gm:
        unreal.BlueprintEditorLibrary.compile_blueprint(game_gm)
        set_map_game_mode(DASH_CRASH, game_gm.generated_class())

    unreal.EditorLoadingAndSavingUtils.load_map(LOBBY)


if __name__ == "__main__":
    main()
