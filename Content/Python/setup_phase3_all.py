"""Run all Phase 3 editor setup scripts in one invocation."""

import importlib.util
import os
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))


def run_script(filename: str):
    path = os.path.join(SCRIPT_DIR, filename)
    unreal.log(f"=== Running {filename} ===")
    spec = importlib.util.spec_from_file_location(filename, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    if hasattr(module, "main"):
        module.main()


def main():
    run_script("setup_phase3_assets.py")
    run_script("setup_phase3_dashcrash.py")
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log("=== Phase 3 setup complete ===")


if __name__ == "__main__":
    main()
