"""Static privacy and output-contract checks for the in-game Test Center."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "Source/NexusVR/NexusVRCharacter.cpp").read_text(encoding="utf-8")
HEADER = (ROOT / "Source/NexusVR/NexusVRCharacter.h").read_text(encoding="utf-8")
BUILD = (ROOT / "Source/NexusVR/NexusVR.Build.cs").read_text(encoding="utf-8")


def main():
    assert "TEST CENTER / DIAGNOSTICS" in SOURCE
    assert "ExportTestReport(true)" in SOURCE and "ExportTestReport(false)" in SOURCE
    assert 'TEXT("recentErrorsAndXRDiagnostics")' in SOURCE
    assert 'TEXT("openxrRuntime")' in SOURCE
    assert 'TEXT("openxrRuntimeNote")' in SOURCE
    assert 'TEXT("leftControllerTracked")' in SOURCE
    assert 'TEXT("rightControllerTracked")' in SOURCE
    assert 'TEXT("sessionMetrics")' in SOURCE
    assert 'TEXT("<UTILISATEUR>")' in SOURCE and 'TEXT("<PROJET>")' in SOURCE
    assert "bAnonymizeTestReport = true" in HEADER
    assert "APERÇU : PAGE PRÉCÉDENTE" in SOURCE and "APERÇU : PAGE SUIVANTE" in SOURCE
    assert "issues/new/choose" in SOURCE and "LaunchURL" in SOURCE
    assert "Aucune donnée n’a été envoyée" in SOURCE
    assert "HttpModule" not in SOURCE and "FHttpModule" not in SOURCE
    assert "NEXUS-VR-TestReport-" in SOURCE and "TestReports" in SOURCE
    assert '"Json"' in BUILD
    assert "EKeys::Up" in SOURCE and "EKeys::Down" in SOURCE and "EKeys::Enter" in SOURCE
    print("OK: Test Center JSON/TXT, preview/anonymization, manual issue link and no automatic upload")


if __name__ == "__main__":
    main()
