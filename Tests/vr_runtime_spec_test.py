"""Static checks for the desktop-safe VR runtime prototype."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
HEADER = (ROOT / "Source/NexusVR/NexusVRCharacter.h").read_text(encoding="utf-8")
SOURCE = (ROOT / "Source/NexusVR/NexusVRCharacter.cpp").read_text(encoding="utf-8")
INPUT = (ROOT / "Config/DefaultInput.ini").read_text(encoding="utf-8")


def main():
    assert "LeftHandMeshes" in HEADER and "RightHandMeshes" in HEADER
    assert 'TEXT("%sFinger%d")' in SOURCE and "TEXT(\"Thumb\")" in SOURCE
    assert "BeginTeleportAim" in HEADER and "UpdateTeleportPreview" in HEADER
    assert "TeleportArcMeshes" in SOURCE and "TeleportLandingMarker" in SOURCE
    assert "SetVisibility(bTeleportDestinationValid)" in SOURCE
    assert "ProjectPointToNavigation" in SOURCE and "NexusTestFloor" in SOURCE
    assert "NexusInteractableDoor" in SOURCE
    assert "ETriggerEvent::Started, this, &ANexusVRCharacter::BeginTeleportAim" in SOURCE
    assert "ETriggerEvent::Completed, this, &ANexusVRCharacter::TryTeleport" in SOURCE
    assert "Input->BindAxis(TEXT(\"NexusWalkForward\")" in SOURCE
    assert "Input->BindAxis(TEXT(\"NexusLookYaw\")" in SOURCE
    assert "EKeys::LeftMouseButton" in SOURCE and "EKeys::LeftShift" in SOURCE
    assert "EKeys::SpaceBar" in SOURCE and "EKeys::LeftControl" in SOURCE
    for axis, scale, key in (
        ("NexusWalkForward", "1.0", "Z"),
        ("NexusWalkForward", "-1.0", "S"),
        ("NexusWalkRight", "-1.0", "Q"),
        ("NexusWalkRight", "1.0", "D"),
    ):
        assert f'AxisName="{axis}",Scale={scale},Key={key})' in INPUT
    for hand in ("Left", "Right"):
        for event, callback in (("Triggered", "Grip"), ("Completed", "Release"), ("Canceled", "Release")):
            assert f"ETriggerEvent::{event}, this, &ANexusVRCharacter::{callback}{hand}" in SOURCE
    print("OK: static VR hand meshes, grip bindings, teleportation and AZERTY")


if __name__ == "__main__":
    main()
