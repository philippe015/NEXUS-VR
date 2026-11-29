"""Static privacy/reliability contract for automatic reports and receiver."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CLIENT = (ROOT / "Source/NexusVR/NexusBugReportSubsystem.cpp").read_text(encoding="utf-8")
HEADER = (ROOT / "Source/NexusVR/NexusBugReportSubsystem.h").read_text(encoding="utf-8")
CHARACTER = (ROOT / "Source/NexusVR/NexusVRCharacter.cpp").read_text(encoding="utf-8")
WORKER = (ROOT / "Services/report-api/worker.js").read_text(encoding="utf-8")
CONFIG = (ROOT / "Config/DefaultGame.ini").read_text(encoding="utf-8")


def main():
    assert "bool bAutomaticUploadConsent = false" in HEADER
    assert "SetAutomaticUploadConsent" in CLIENT and "CancelRequest" in CLIENT
    assert 'TEXT("explicitUploadConsent")' in CLIENT
    assert "https://" in CLIENT and "return FString()" in CLIENT
    assert 'TEXT("session-active.marker")' in CLIENT and "RecoverInterruptedSession" in CLIENT
    assert "OnHandleSystemError" in CLIENT and 'TEXT("fatal-crash.marker")' in CLIENT
    for field in ("fpsAverage", "ramAvailableBytes", "vramDedicatedBytes", "openxrSystem", "gitCommit",
                  "leftControllerTracked", "rightControllerTracked", "graphicsErrors", "controllerIssues"):
        assert f'TEXT("{field}")' in CLIENT
    assert "Sanitize(" in CLIENT and "Report->SetBoolField(TEXT(\"automaticallyAnonymized\"), true)" in CLIENT
    assert "FRegexMatcher" in CLIENT and "Bearer" in CLIENT and "<EMAIL>" in CLIENT and "<IP>" in CLIENT
    assert "Saved" in CLIENT and "IncidentQueue" in CLIENT
    assert "RecoverInterruptedSession();" in CLIENT and "DispatchQueuedReports();" in CLIENT
    assert "SetAutomaticUploadConsent(bEnable)" in CHARACTER
    assert "issue GitHub publique" in CHARACTER or "issues GitHub publiques" in CHARACTER
    assert 'Endpoint=' in CONFIG and "GITHUB_TOKEN" not in CONFIG
    assert "GITHUB_TOKEN" in WORKER and "automaticallyAnonymized !== true" in WORKER
    assert "explicitUploadConsent !== true" in WORKER
    assert "sanitizeReport(report)" in WORKER and "authorization=<MASQUÉ>" in WORKER
    assert "MAX_REQUESTS_PER_IP_PER_HOUR" in WORKER and "issue:${fingerprint}" in WORKER
    assert "GITHUB_TOKEN" not in CHARACTER and "HttpModule" not in CHARACTER
    print("OK: local crash/error queue, opt-in HTTPS upload, anonymized telemetry and server-side GitHub token contract")


if __name__ == "__main__":
    main()
