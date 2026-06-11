"""
Remove W_CharCreation Blueprint click handlers handled by C++ NetCharCreationWidget:
Host/Join, gender, randomize, part arrows, face button.

Safe to skip if WidgetBlueprint graph API is unavailable (UE 5.7+).
"""

import unreal

WIDGET_PATH = "/Game/Blueprints/UMG/W_CharCreation"

CPP_HANDLED_BUTTONS = (
    "btnHostGame",
    "btnJoinGame",
    "GenderButton",
    "RandomizeButton",
    "Chest_L",
    "Chest_R",
    "Legs_L",
    "Legs_R",
    "Hand_L",
    "Hand_R",
    "FaceButton",
)


def remove_button_click_bindings(blueprint):
    removed = 0
    try:
        all_graphs = list(blueprint.get_editor_property("ubergraph_pages") or [])
        all_graphs.extend(blueprint.get_editor_property("function_graphs") or [])
    except Exception as exc:
        unreal.log_warning(f"Skipping graph cleanup (API unavailable): {exc}")
        return 0

    for graph in all_graphs:
        nodes = list(graph.get_editor_property("nodes") or [])
        for node in nodes:
            class_name = node.get_class().get_name()
            node_name = node.get_name()

            if "ComponentBoundEvent" not in class_name:
                continue

            if any(button_name in node_name for button_name in CPP_HANDLED_BUTTONS):
                graph.remove_node(node)
                removed += 1
                unreal.log(f"Removed node: {node_name}")

    return removed


def main():
    blueprint = unreal.load_asset(WIDGET_PATH)
    if not blueprint:
        unreal.log_error(f"Widget not found: {WIDGET_PATH}")
        return

    count = remove_button_click_bindings(blueprint)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    unreal.log(f"Removed {count} Blueprint button bindings from W_CharCreation (C++ handles clicks).")


if __name__ == "__main__":
    main()
