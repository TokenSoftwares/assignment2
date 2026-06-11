"""
Fix Lobby level blueprint: Event_HostGame / Event_JoinAGame were opening
missing /Game/ThirdPersonBP/Maps/ThirdPersonExampleMap and killing PIE.

Clears those event graphs so only the C++ widget handles Host/Join.
"""

import unreal

MAP_PATH = "/Game/Maps/Lobby"


def get_level_blueprint():
    unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if level_editor:
        world = unreal.EditorLevelLibrary.get_editor_world()
        blueprint = level_editor.get_level_script_blueprint(world)
        if blueprint:
            return blueprint

    return None


def clear_custom_event_nodes(blueprint, event_names):
    """Remove all nodes except the entry node inside named custom event graphs."""
    graphs = blueprint.get_editor_property("ubergraph_pages") or []
    graphs += blueprint.get_editor_property("function_graphs") or []

    for graph in graphs:
        graph_name = graph.get_name()
        if graph_name not in event_names:
            continue

        nodes = list(graph.get_editor_property("nodes") or [])
        for node in nodes:
            if isinstance(node, unreal.K2Node_FunctionEntry):
                continue
            graph.remove_node(node)
            unreal.log(f"Removed node from {graph_name}: {node.get_name()}")


def main():
    blueprint = get_level_blueprint()
    if not blueprint:
        unreal.log_error("Could not find Lobby level blueprint.")
        return

    unreal.log(f"Found level blueprint: {blueprint.get_name()}")
    clear_custom_event_nodes(blueprint, {"Event_HostGame", "Event_JoinAGame"})

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log("Lobby level blueprint patched: removed broken OpenLevel nodes.")


if __name__ == "__main__":
    main()
