"""Static checks for distinct version and validation gates in release scripts."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BUILD = (ROOT / "Scripts/Build-WindowsInstaller.ps1").read_text(encoding="utf-8")
PUBLISH = (ROOT / "Scripts/Publish-WindowsInstaller.ps1").read_text(encoding="utf-8")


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
    print("OK: numbered experimental releases have version-specific gates and four required artifacts")


if __name__ == "__main__":
    main()
