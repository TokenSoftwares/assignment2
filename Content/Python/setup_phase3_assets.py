"""
Run from Unreal Editor: Tools -> Execute Python Script

Phase 3 UI setup:
  - W_MatchHud   (timer + victory overlay)
  - W_GameResults (optional standalone results widget)
  - Assign W_MatchHud to BP_NetPlayerController
  - Assign W_Nameplate to BP_NetAvatar (if missing)
"""

import unreal

W_MATCH_HUD = "/Game/Blueprints/UMG/W_MatchHud"
W_GAME_RESULTS = "/Game/Blueprints/UMG/W_GameResults"
W_NAMEPLATE = "/Game/Blueprints/UMG/W_Nameplate"
BP_NET_PC = "/Game/Blueprints/BP_NetPlayerController"
BP_NET_AVATAR = "/Game/Blueprints/BP_NetAvatar"

MATCH_HUD_PARENT = "/Script/Assignment2.NetMatchHudWidget"
RESULTS_PARENT = "/Script/Assignment2.NetGameResultsWidget"
NAMEPLATE_PARENT = "/Script/Assignment2.NetNameplateWidget"


def create_widget(asset_name, folder, parent_class_path):
    asset_path = f"{folder}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log(f"Already exists: {asset_path}")
        return unreal.load_asset(asset_path)

    factory = unreal.WidgetBlueprintFactory()
    parent_class = unreal.load_class(None, parent_class_path)
    factory.set_editor_property("parent_class", parent_class)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    widget = asset_tools.create_asset(asset_name, folder, unreal.WidgetBlueprint, factory)
    unreal.log(f"Created {asset_path}")
    return widget


def widget_generated_class_path(asset_path: str) -> str:
    asset_name = asset_path.rsplit("/", 1)[-1]
    return f"{asset_path}.{asset_name}_C"


def assign_class_property(blueprint_path, property_name, widget_asset_path):
    blueprint = unreal.load_asset(blueprint_path)
    widget_class = unreal.load_class(None, widget_generated_class_path(widget_asset_path))
    if not blueprint or not widget_class:
        unreal.log_warning(f"Could not assign {property_name} on {blueprint_path}")
        return

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    cdo = unreal.get_default_object(blueprint.generated_class())
    cdo.set_editor_property(property_name, widget_class)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    unreal.log(f"Set {property_name} on {blueprint_path}")


def main():
    create_widget("W_MatchHud", "/Game/Blueprints/UMG", MATCH_HUD_PARENT)
    create_widget("W_GameResults", "/Game/Blueprints/UMG", RESULTS_PARENT)
    create_widget("W_Nameplate", "/Game/Blueprints/UMG", NAMEPLATE_PARENT)

    assign_class_property(BP_NET_PC, "match_hud_widget_class", W_MATCH_HUD)
    assign_class_property(BP_NET_AVATAR, "nameplate_widget_class", W_NAMEPLATE)

    unreal.log("Phase 3 widget assets created.")
    unreal.log("C++ builds timer/nameplate UI automatically if Blueprint widgets are empty.")
    unreal.log("Next: run setup_phase3_dashcrash.py to wire DashCrash map + dash bounds volume.")
    unreal.log("Optional custom widgets:")
    unreal.log("  W_MatchHud: TimerText, ResultsOverlay, ResultsText")
    unreal.log("  W_Nameplate: NicknameLabel, TeamLabel, optional TeamOutline border")
    unreal.log("  W_GameResults: ResultsOverlay, ResultsText (optional)")


if __name__ == "__main__":
    main()
