#include "NexusMigrationSave.h"

namespace
{
    bool InArena(const FTransform& T)
    {
        if (T.ContainsNaN() || !T.GetRotation().IsNormalized()) return false;
        const FVector P=T.GetLocation(), S=T.GetScale3D();
        return FMath::Abs(P.X)<780 && FMath::Abs(P.Y)<780 && P.Z>=0 && P.Z<=250 &&
            S.X>=.05 && S.X<=2 && S.Y>=.05 && S.Y<=2 && S.Z>=.05 && S.Z<=2;
    }
}
bool FNexusCheckpoint::IsValid() const
{
    if (Schema!=1 || !TransferId.IsValid() || CreatedUtc.GetTicks()<=0 ||
        !InArena(SuccessorTransform) || !SuccessorTransform.GetScale3D().Equals(FVector::OneVector) ||
        SuccessorTransform.GetLocation().Z<88 || Props.Num()!=3) return false;
    for (const auto& P:Props)
        if (!InArena(P.Transform) || !FMath::IsFinite(P.MassKg) || P.MassKg<.1f || P.MassKg>25.f) return false;
    return true;
}
