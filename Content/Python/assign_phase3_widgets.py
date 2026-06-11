"""Assign Phase 3 widget classes to blueprints (safe to re-run)."""

import unreal

W_MATCH_HUD = "/Game/Blueprints/UMG/W_MatchHud"
W_NAMEPLATE = "/Game/Blueprints/UMG/W_Nameplate"
BP_NET_PC = "/Game/Blueprints/BP_NetPlayerController"
BP_NET_AVATAR = "/Game/Blueprints/BP_NetAvatar"


def generated_class(asset_path: str) -> str:
    name = asset_path.rsplit("/", 1)[-1]
    return f"{asset_path}.{name}_C"


def assign(blueprint_path: str, property_name: str, widget_asset_path: str):
    blueprint = unreal.load_asset(blueprint_path)
    widget_class = unreal.load_class(None, generated_class(widget_asset_path))
    if not blueprint or not widget_class:
        unreal.log_warning(f"Assign failed: {blueprint_path} <- {widget_asset_path}")
        return

    if not blueprint.generated_class():
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)

    cdo = unreal.get_default_object(blueprint.generated_class())
    cdo.set_editor_property(property_name, widget_class)
    unreal.EditorAssetLibrary.save_asset(blueprint_path, only_if_is_dirty=False)
    unreal.log(f"Assigned {property_name} on {blueprint_path}")


def main():
    assign(BP_NET_PC, "match_hud_widget_class", W_MATCH_HUD)
    assign(BP_NET_AVATAR, "nameplate_widget_class", W_NAMEPLATE)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log("Widget assignment complete.")


if __name__ == "__main__":
    main()
