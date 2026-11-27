#pragma once
// Pure scoring policy: no Unreal dependency; also used by the standalone tests.
#include <cmath>

namespace NexusHostPolicy
{
    struct Sample
    {
        double P95FrameMs = -1;
        double AvailableGiB = -1;
    };
    inline bool ValidFrame(double V) { return std::isfinite(V) && V > 0 && V <= 1000; }
    inline bool ValidMemory(double V) { return std::isfinite(V) && V >= 0 && V <= 4096; }
    inline double Clamp01(double V) { return V < 0 ? 0 : (V > 1 ? 1 : V); }
    inline bool Ready(const Sample& S) { return ValidFrame(S.P95FrameMs) && ValidMemory(S.AvailableGiB); }
    // Admission hysteresis: block at severe pressure, resume only with margin.
    inline bool UpdateBlocked(const Sample& S, bool WasBlocked)
    {
        if (!Ready(S)) return WasBlocked;
        if (WasBlocked) return S.P95FrameMs > 17.0 || S.AvailableGiB < 2.0;
        return S.P95FrameMs >= 22.0 || S.AvailableGiB < 1.0;
    }
    // A partial suitability score, NOT a benchmark or CPU/GPU utilisation.
    // Only rank candidates with actual telemetry and an available ping.
    inline int Score(const Sample& S, int PingMs, bool Blocked)
    {
        if (!Ready(S) || PingMs < 0 || PingMs >= 9999 || Blocked) return -1;
        const double Latency = Clamp01(1.0 - PingMs / 150.0);
        const double Frame = Clamp01((22.0 - S.P95FrameMs) / (22.0 - 11.0));
        const double Memory = Clamp01(S.AvailableGiB / 4.0);
        return static_cast<int>(100.0 * (0.45 * Latency + 0.40 * Frame + 0.15 * Memory) + 0.5);
    }
}
