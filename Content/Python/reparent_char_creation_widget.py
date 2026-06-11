"""Reparent W_CharCreation to NetCharCreationWidget so Host/Join C++ runs."""

import unreal

WIDGET_PATH = "/Game/Blueprints/UMG/W_CharCreation"
PARENT_CLASS_PATH = "/Script/Assignment2.NetCharCreationWidget"


def main():
    parent_class = unreal.load_class(None, PARENT_CLASS_PATH)
    if not parent_class:
        unreal.log_error("NetCharCreationWidget C++ class not found. Compile first.")
        return

    widget_bp = unreal.load_asset(WIDGET_PATH)
    if not widget_bp:
        unreal.log_error(f"Widget not found: {WIDGET_PATH}")
        return

    unreal.BlueprintEditorLibrary.reparent_blueprint(widget_bp, parent_class)
    unreal.BlueprintEditorLibrary.compile_blueprint(widget_bp)
    unreal.EditorAssetLibrary.save_loaded_asset(widget_bp)
    unreal.log(f"Reparented {WIDGET_PATH} -> NetCharCreationWidget")


if __name__ == "__main__":
    main()
