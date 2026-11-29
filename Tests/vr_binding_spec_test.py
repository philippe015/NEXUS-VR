"""Static regression check for OpenXR controller profiles in setup_vr_test.py."""
import ast
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / "Scripts" / "setup_vr_test.py"
EXPECTED_ACTIONS = {
    "IA_MoveForward",
    "IA_MoveRight",
    "IA_Turn",
    "IA_LeftGrip",
    "IA_RightGrip",
    "IA_Teleport",
    "IA_Menu",
}


def load_specs():
    tree = ast.parse(SCRIPT.read_text(encoding="utf-8"))
    for node in ast.walk(tree):
        if isinstance(node, ast.Assign) and any(
            isinstance(target, ast.Name) and target.id == "specs"
            for target in node.targets
        ):
            return ast.literal_eval(node.value)
    raise AssertionError("The controller binding specification is missing")


def main():
    specs = load_specs()
    assert {action for action, _, _ in specs} == EXPECTED_ACTIONS
    source = SCRIPT.read_text(encoding="utf-8")
    assert 'get_editor_property("default_key_mappings")' in source
    assert 'get_editor_property("mappings")' in source
    assert 'identity in seen' in source
    for action, keys, _ in specs:
        profiles = {key.split("_", 1)[0] for key in keys}
        assert profiles == {"OculusTouch", "ValveIndex"}, (action, profiles)
        assert len(keys) == len(set(keys)), (action, keys)
    print(f"OK: {len(specs)} actions have OculusTouch and ValveIndex OpenXR bindings")


if __name__ == "__main__":
    main()
