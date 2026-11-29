"""Static checks for the desktop-safe VR runtime prototype."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
HEADER = (ROOT / "Source/NexusVR/NexusVRCharacter.h").read_text(encoding="utf-8")
SOURCE = (ROOT / "Source/NexusVR/NexusVRCharacter.cpp").read_text(encoding="utf-8")
INPUT = (ROOT / "Config/DefaultInput.ini").read_text(encoding="utf-8")
REPORTS = (ROOT / "Source/NexusVR/NexusBugReportSubsystem.cpp").read_text(encoding="utf-8")
REPORTS_H = (ROOT / "Source/NexusVR/NexusBugReportSubsystem.h").read_text(encoding="utf-8")
LAUNCHER = (ROOT / "Installer/NexusLauncher.cs").read_text(encoding="utf-8-sig")
HUD = (ROOT / "Source/NexusVR/NexusVRGameMode.cpp").read_text(encoding="utf-8")


def main():
    assert "LeftGlove" in HEADER and "RightGlove" in HEADER
    assert "Finger < 5" in SOURCE and "bThumb ? 2 : 3" in SOURCE
    assert "BatchUpdateInstancesTransforms" in SOURCE
    assert "GetClosestPointOnCollision" in SOURCE and "GripRotationOffset" in SOURCE
    assert "SecondaryObjectRotation[1 - Index]" in SOURCE
    assert "Grip invalidated" in SOURCE and "SweepSingleByObjectType" in SOURCE
    assert "SetHapticsByValue" in SOURCE and "OnGripActivated.Broadcast" in SOURCE
    assert "NEXUS_CONTROLLER_%s_TRACKED" in SOURCE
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
    assert "bool bSmoothMovement = true;" in HEADER
    assert "StickDeadZone = .2f" in SOURCE
    assert "FMath::Sign(Input) * Magnitude" in SOURCE
    assert SOURCE.count("ScaleMovementAxis(V.Get<float>())") == 2
    assert "HMD->GetComponentRotation().Yaw + 90.f" in SOURCE
    assert 'GetBool(LocomotionSection, TEXT("SmoothMovement")' in SOURCE
    assert 'SetBool(LocomotionSection, TEXT("SmoothMovement")' in SOURCE
    assert "GConfig->Flush(false, GGameUserSettingsIni)" in SOURCE
    assert "RefreshLocalGrip(true, EnhancedInput);" in SOURCE
    assert "RefreshLocalGrip(false, EnhancedInput);" in SOURCE
    assert "RecoverLocalGrip(bLeft);" in SOURCE
    assert "const float Curl = GripPressure(Input->GetActionValue(Action));" in SOURCE
    assert "if (Curl < GripReleaseThreshold)" in SOURCE
    assert "bGripRequiresNeutral[Index]" in SOURCE
    assert "!Component->IsSimulatingPhysics()" in SOURCE
    assert "!IsLocallyControlled() && Now-Last < .15" in SOURCE
    assert "!bPressed && !bLeft && bDesktopHolding" in SOURCE
    assert "S->Join(MenuIndex-10)" in SOURCE
    assert 'launch.EnvironmentVariables["XR_RUNTIME_JSON"] = manifest' in LAUNCHER
    assert "bVRRequested = FParse::Param" in SOURCE
    assert "const bool bNewDesktopControls = !bVRRequested && !bUseXR" in SOURCE
    assert "RefreshXRControlMode();" in SOURCE
    assert "IsVRStartupPending" in HUD and "rendu stereo ne demarre pas" in HUD
    assert "OpenXRDeadline = FPlatformTime::Seconds() + 120.0" in REPORTS
    assert "bOpenXRFailureReported" in REPORTS_H
    assert "OpenXRLaunchId.IsEmpty() || bOpenXRReadyReported" in REPORTS
    assert "Keep polling after the warning" in REPORTS
    assert "private bool failureObserved;" in LAUNCHER
    assert 'tail.Contains("NEXUS_OPENXR_START_FAILED " + attempt) && !failureObserved' in LAUNCHER
    assert "Le suivi continue pour detecter un casque tardif" in LAUNCHER
    assert 'tail.Contains("NEXUS_OPENXR_READY " + attempt)' in LAUNCHER
    for hand in ("Left", "Right"):
        for event, callback in (("Triggered", "Grip"), ("Completed", "Release"), ("Canceled", "Release")):
            assert f"ETriggerEvent::{event}, this, &ANexusVRCharacter::{callback}{hand}" in SOURCE
    print("OK: static VR hand meshes, grip bindings, teleportation and AZERTY")


if __name__ == "__main__":
    main()
