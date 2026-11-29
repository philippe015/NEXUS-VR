"""Static checks for distinct version and validation gates in release scripts."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BUILD = (ROOT / "Scripts/Build-WindowsInstaller.ps1").read_text(encoding="utf-8")
PUBLISH = (ROOT / "Scripts/Publish-WindowsInstaller.ps1").read_text(encoding="utf-8")
LAUNCHER = (ROOT / "Installer/NexusLauncher.cs").read_text(encoding="utf-8")
INSTALLER = (ROOT / "Installer/NexusVR.iss").read_text(encoding="utf-8")
REPORTS = (ROOT / "Source/NexusVR/NexusBugReportSubsystem.cpp").read_text(encoding="utf-8")


def main():
    assert "v0.1.6-windows-test.$ReleaseNumber" in BUILD
    assert "v0.1.7-vr-test.$ReleaseNumber" in BUILD
    assert "sourceBranch -ne 'main'" in BUILD
    assert "sourceBranch -ne 'vr-0.1.7'" in BUILD
    assert "D:\\NexusBuilds" in BUILD
    for artifact in ("NEXUS-VR-Setup.exe", "SHA256SUMS.txt", "build-info.json", "RELEASE-NOTES.md"):
        assert artifact in BUILD and artifact in PUBLISH
    assert "$OfflineTestPassed" in PUBLISH
    assert "$CppBuildPassed" in PUBLISH and "$PackagedSmokeTestPassed" in PUBLISH
    assert "git/matching-refs/tags/$tag" in PUBLISH
    assert "--prerelease" in PUBLISH
    for mode in ("Jouer sur écran PC", "Jouer en VR avec SteamVR"):
        assert mode in LAUNCHER
    assert "Jouer en VR avec Meta Quest Link" not in LAUNCHER
    assert 'const string expected = "steamxr_win64.json"' in LAUNCHER
    assert "ReadTracking" in LAUNCHER
    assert 'vr ? " -vr" : " -nohmd"' in LAUNCHER
    assert "RegistryView.Registry64" in LAUNCHER and "XR_RUNTIME_JSON" in LAUNCHER
    for registry_write in (".SetValue(", ".CreateSubKey(", ".DeleteValue("):
        assert registry_write not in LAUNCHER
    for marker in ("NEXUS_OPENXR_READY", "NEXUS_OPENXR_START_FAILED"):
        assert f'{marker} " + attempt' in LAUNCHER and marker in REPORTS
    assert "NEXUS-VR-017-VR-Test" in INSTALLER and "NEXUS-VR-Windows-Test" in INSTALLER
    assert "Nexus City - VR" in INSTALLER and "NexusLauncher.exe" in INSTALLER
    print("OK: numbered experimental releases have version-specific gates and four required artifacts")


if __name__ == "__main__":
    main()
