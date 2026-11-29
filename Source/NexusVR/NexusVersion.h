#pragma once

// Source unique de la version de build utilisée pour la découverte LAN (NEXUS_BUILD).
//
// À synchroniser avec Config/DefaultGame.ini →
//   [/Script/EngineSettings.GeneralProjectSettings] ProjectVersion
//
// Ne jamais laisser les deux diverger : deux builds de versions différentes ne se
// découvrent pas sur le LAN (le filtre Tag != BuildTag de UNexusSessionSubsystem::OnFind
// rejette les sessions d'une autre version).
//
// Ce tag identifie la LIGNE de développement (ex. « 0.1.7-dev »), pas une préversion
// précise (v0.1.7-vr-test.N) : deux préversions de la même ligne doivent pouvoir se
// rejoindre sur le LAN.

#include "CoreMinimal.h"

#define NEXUS_BUILD_TAG TEXT("0.1.7-dev")
