# NEXUS VR v0.1.7 — préparation VR

**Branche :** `vr-0.1.7` · **Moteur visé :** Unreal Engine 5.9.0 · **État :** préparation et audit de code ; aucune validation Quest 3, SteamVR ou cadence VR n'est acquise.

Cette branche conserve le parcours bureau AZERTY de v0.1.6 et son installateur. Ne pas modifier les cartes `NexusCity` et `VRTest` pour ce travail. Tout essai Unreal qui exige une modification de niveau doit utiliser une carte de test neuve dans une copie du projet.

## Audit de la base existante

| Domaine | Déjà présent dans le code | À compléter ou à vérifier sur matériel |
|---|---|---|
| OpenXR / Quest Link / SteamVR | Plugin `OpenXR` activé, caméra HMD, `MotionControllerComponent` gauche/droite et source `RightAim`. | Détecter et consigner le runtime réellement actif; valider la session séparément avec Meta Quest Link puis SteamVR. Les manifestes présents ne prouvent pas le fonctionnement. |
| Mains et contrôleurs | Deux marqueurs sphériques attachés aux contrôleurs; pose distante et suivi de perte de tracking. | Remplacer les sphères par un modèle de main/contrôleur adapté au profil OpenXR ou garder un modèle neutre fiable. Vérifier l'orientation, la hauteur au sol et la visibilité en jeu. |
| Saisie physique | `PhysicsHandle`, portée, tag `NexusGrabbable`, contrôle d'autorité, libération si le suivi est perdu. | Vérifier les bindings de grip OpenXR pour les profils Quest Touch et SteamVR; tester les deux mains, collisions, relâchement et objets du pavillon. |
| Déplacements | Translation fluide optionnelle, rotation par crans, téléportation par visée droite avec contrôle pente/navmesh et position sûre. | Relier explicitement les options de confort à un réglage utilisateur; contrôler les transitions de tracking et l'accessibilité des zones du pavillon. |
| Portes et équipements | Le code de déplacement/saisie générique ne constitue pas une interaction porte ou équipement documentée. | Inventorier les acteurs réellement interactifs du pavillon; définir pour chacun proximité, action, retour visuel/sonore, état bloqué et reprise après sauvegarde. |
| AZERTY / souris | Les mappings clavier ZQSD et souris sont conservés et les 11 essais utilisateur v0.1.6 sont rapportés réussis. | Ajouter une non-régression après chaque changement de mapping XR. |
| Graphismes / confort | Réglages projet orientés rendu desktop, DX12 Windows, anticrénelage et éclairage; pas de profil de qualité VR validé. | Mesurer d'abord; produire des préréglages réversibles, contrôler résolution par œil, reprojection, latence, scintillement, lisibilité et confort. Ne pas activer Lumen/Nanite ou changer RHI sans mesure. |

Le générateur `Scripts/setup_vr_test.py` ajoute maintenant les sept actions aux profils `OculusTouch` et `ValveIndex` sans retirer les mappages existants. Un test statique a réussi et les clés ainsi que les profils sont confirmés dans les sources d'Unreal Engine 5.9. Le contexte d'entrée `.uasset` n'a pas encore été régénéré dans l'éditeur; les bindings en jeu restent donc à vérifier. Les marqueurs sont encore des sphères, sans modèle de main articulé. Le plugin OpenXR est le chemin commun recommandé par Unreal pour Meta Link et SteamVR; le plugin SteamVR historique ne doit pas être ajouté sans besoin de fonctionnalité spécifique. Voir la [documentation Epic OpenXR](https://dev.epicgames.com/documentation/unreal-engine/openxr-prerequisites-in-unreal-engine) et [SteamVR via Unreal](https://dev.epicgames.com/documentation/unreal-engine/developing-for-steamvr-in-unreal-engine).

## Parcours d'évolution

1. **Socle OpenXR reproductible** — noter moteur, commit, pilote, runtime actif, connexion Quest Link/Air Link, profil de contrôleur et journaux. Pas de changement de plugin concurrent.
2. **Présence des mains** — dissocier suivi (données OpenXR), représentation visuelle et interaction. Modèle neutre avec fallback visible; cacher seulement la main réellement non suivie.
3. **Locomotion de confort** — conserver rotation par crans par défaut; ajouter un mode rotation fluide seulement opt-in et configurable. Téléportation avec arc indicatif, destination valide/invalidée, limites de portée et hauteur capsule vérifiée.
4. **Saisie et pavillon 03** — critères par objet (prise main gauche/droite, maintien, collision, relâchement); interaction des portes et équipements sans détruire/écraser les acteurs de carte. Prototyper sur copie ou acteurs C++ dédiés.
5. **Qualité graphique** — établir une scène et une durée fixes; comparer des réglages un par un; maintenir le mode desktop distinct du preset VR.
6. **Mesure et confort** — enregistrer temps CPU/GPU/Frame et métriques runtime sur session stable; questionnaire inconfort, double vision, dérive hauteur et perte de tracking.

## Matrice de recette casque

| Passage | Runtime actif | Connexion | Carte | Résultat à consigner |
|---|---|---|---|---|
| A | Meta Quest Link OpenXR | Link USB | VRTest puis pavillon 03 | session, deux yeux, tête, mains, hauteur, interactions, log |
| B | Meta Quest Link OpenXR | Air Link | mêmes zones | mêmes mesures + stabilité réseau |
| C | SteamVR OpenXR | Quest via Steam Link/Link compatible, ou casque SteamVR disponible | VRTest puis pavillon 03 | runtime SteamVR confirmé, contrôleurs, erreurs, log |
| D | Runtime de comparaison | même connexion que A | scène fixe 10 min | Frame/Game/Draw/GPU, pics et percentiles, température/VRAM, confort |

Ne pas intervertir deux runtimes dans une même exécution. Capturer l'état du runtime avant le lancement et les journaux après fermeture. Epic indique `stat unit` pour différencier Frame/Game/Draw/GPU; compléter par l'outil de frame timing du runtime. La cible théorique est 13,89 ms à 72 Hz et 11,11 ms à 90 Hz. Une cadence n'est validée que si les mesures prolongées dans le casque le démontrent, sans déduire le taux d'images à partir d'un écran PC. Référence: [Epic XR performance](https://dev.epicgames.com/documentation/unreal-engine/xr-performance-and-profiling-in-unreal-engine) et [commandes stat](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine).

## Capture de diagnostics

`Scripts/Collect-VRDiagnostics.ps1` collecte en lecture seule les versions Windows/moteur, CPU, GPU/driver, mémoire et espace disque si accessibles, température GPU via `nvidia-smi`, zones thermiques ACPI si exposées, manifeste du runtime OpenXR actif, processus NEXUS VR et journaux accessibles. Les mesures absentes sont signalées dans le rapport. La syntaxe du script est vérifiée; son exécution n'a pas été vérifiée dans cette session, car la stratégie PowerShell locale refuse le lancement de scripts. Ne pas contourner cette règle. Les rapports peuvent contenir des chemins personnels : garder le dossier de sortie local, l'examiner et retirer les données sensibles avant tout partage. Il ne change ni runtime, ni paramètres système, ni sauvegarde.

## État de l'intégration Unreal

Le moteur 5.9.0 CL 60738873 est installé. Aucun outil MCP Unreal n'est exposé dans la session et aucun serveur local ne répond au port 8000. Le script de génération des assets n'a donc pas été exécuté dans Unreal; ni la carte originale ni son asset d'entrée n'ont été modifiés. La compilation est aussi en attente, faute d'accès aux compteurs système RAM/CPU/températures requis par `AGENTS.md`.

## Critères de sortie v0.1.7

- Meta Quest 3/Link et SteamVR/OpenXR testés et consignés séparément sur casque réel.
- Suivi tête/main, prise gauche/droite, locomotion, snap turn, téléportation, portes et équipements du pavillon testés; parcours bureau ZQSD/souris toujours fonctionnel.
- Logs sans erreurs XR/D3D12 bloquantes; incident et capture conservés si échec.
- 72 Hz mesurés sur le casque cible avant de fixer le premier objectif. 90 Hz reste un objectif distinct, non garanti.
- Aucun changement de carte originale; aucune publication ou nouvelle compilation lourde avant revue des résultats et capacité RAM/VRAM du PC.
