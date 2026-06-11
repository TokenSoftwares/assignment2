"""
Run from Unreal Editor: Tools -> Execute Python Script

Creates W_Nameplate widget and assigns it to BP_NetAvatar.
"""

import unreal

W_NAMEPLATE = "/Game/Blueprints/UMG/W_Nameplate"
BP_NET_AVATAR = "/Game/Blueprints/BP_NetAvatar"
PARENT_CLASS = "/Script/Assignment2.NetNameplateWidget"


def create_nameplate_widget():
    if unreal.EditorAssetLibrary.does_asset_exist(W_NAMEPLATE):
        unreal.log(f"Already exists: {W_NAMEPLATE}")
        return unreal.load_asset(W_NAMEPLATE)

    factory = unreal.WidgetBlueprintFactory()
    parent_class = unreal.load_class(None, PARENT_CLASS)
    factory.set_editor_property("parent_class", parent_class)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    widget = asset_tools.create_asset(
        "W_Nameplate",
        "/Game/Blueprints/UMG",
        unreal.WidgetBlueprint,
        factory,
    )
    unreal.log(f"Created {W_NAMEPLATE} — open it and add a TextBlock named NameLabel.")
    return widget


def assign_nameplate_to_avatar():
    blueprint = unreal.load_asset(BP_NET_AVATAR)
    widget_class = unreal.load_class(None, W_NAMEPLATE + ".W_Nameplate_C")
    if not blueprint or not widget_class:
        unreal.log_warning("Could not load BP_NetAvatar or W_Nameplate.")
        return

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    cdo = unreal.get_default_object(blueprint.generated_class())
    cdo.set_editor_property("nameplate_widget_class", widget_class)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    unreal.log(f"Assigned W_Nameplate to {BP_NET_AVATAR}")


def main():
    create_nameplate_widget()
    assign_nameplate_to_avatar()
    unreal.log("Open W_Nameplate, add TextBlock 'NameLabel', compile, then test PIE.")


if __name__ == "__main__":
    main()
