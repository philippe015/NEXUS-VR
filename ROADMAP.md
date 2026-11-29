# Feuille de route NEXUS VR

SteamVR est le seul runtime VR officiellement ciblé via OpenXR et Unreal Engine 5.9.0. Le mode écran et les profils Quest Touch restent disponibles. Index, Vive, Pico et Pimax nécessitent une recette physique propre. Les mains articulées, interactions et mesures 72/90 Hz sont détaillées dans le [plan VR](VR-ROADMAP-017.md#orientation-steamvr-permanente-et-candidat-test4).

Date de référence : 27 novembre 2026. Les objectifs ci-dessous ne constituent pas des fonctionnalités validées.

| Version | Objectifs | État |
|---|---|---|
| v0.1.7 | Meta Quest 3, OpenXR et SteamVR; mains et prises physiques; locomotion et interactions du pavillon 03; confort et mesures | Anomalie de démarrage OpenXR suivie dans [GitHub #1](https://github.com/philippe015/NEXUS-VR/issues/1). Correctif poussé pour empêcher le repli bureau lors d’une demande VR et reconnaître une stéréo initialisée tardivement; tests statiques réussis. Compilation suspendue : 1,49 Gio de RAM disponible sur 15,69 Gio, charge mémoire à 90 %, CPU/température CPU non mesurables. Aucun essai SteamVR/Quest 3 ni préversion v0.1.7 validé/publié. Voir [plan VR](VR-ROADMAP-017.md) |
| v0.1 | Prototype OpenXR, locomotion, téléportation, mains et saisie | En développement — éditeur Linux compilé et essais PC sans casque validés, OpenXR à vérifier |
| v0.1.6-dev | Pavillon 03 accessible, intérieur éclairé, course solo, saut et accroupissement au clavier | Validé en solo sous Linux dans l’éditeur |
| v0.1.6-dev | Prérequis et version des cartes pour Windows 11 x64 | UE 5.9.0 CL 60738873, SDK validé avec Turnkey 5.9 et cible éditeur compilée avec MSVC v143 |
| v0.1.6-dev | Matériaux instanciés de Nexus City dans le paquet Win64 | Onze matériaux vérifiés dans le niveau, cuisson réussie et chargement en D3D12 sans avertissement ISM. Recette de diffusion en attente |
| v0.1.6-dev | Installation et parcours Nexus City en AZERTY sur l’Acer Nitro | 11 essais utilisateur réussis le 28 novembre 2026. La recette hors ligne requiert un autre environnement Windows 11 propre, car Windows Sandbox est indisponible sur l’édition Famille du poste |
| v0.2 | Terrain exploratoire, matériaux PBR et éclairage | Planifié |
| v0.3 | Portes, outils, inventaire physique | Planifié |
| v0.4 | Véhicules et cockpits | Planifié |
| v0.5 | PNJ et dialogues | Planifié |
| v0.6 | Météo, cycle jour/nuit et son spatialisé | Planifié |
| v0.7 | Missions et sauvegarde | Planifié |
| v0.8 | Profilage, confort et optimisation | Planifié |
| v0.9 | Installateur Windows et désinstallation | Planifié |
| v1.0 | Version publique après validation | Planifié |

## Critères de validation v0.1
- Compilation Windows x64 avec une version UE5 fixée et documentée.
- Démarrage sur Meta Quest 3 via OpenXR avec runtime PCVR configuré.
- Mouvements, téléportation, rotation par crans, saisie et relâchement testés.
- Mesure du temps de trame CPU/GPU et de la mémoire sur matériel réel.
- Installation sur un PC de test sans éditeur Unreal.

Cible initiale : 72 Hz, à vérifier en conditions réelles. 90 Hz seulement si le profilage le permet.

## Feuille de route réseau (NDN, planifiée)

| Version | Objectif |
|---|---|
| v0.1.2 | Deux joueurs, un hôte volontaire — sources publiées, tests en attente |
| v0.1.3 | Découverte LAN et menu VR — sources publiées, tests en attente |
| v0.1.4 | Classement des hôtes LAN et protection d’admission — sources publiées, 17 assertions C++ réussies, tests Unreal en attente |
| v0.1.5 | Transfert de sauvegarde et reprise manuelle — sources publiées, essais en attente ; migration automatique à développer |
| v0.2 | Optimisation de la réplication |
| v0.3 | Recherche sur les secteurs distribués |

Voir [architecture NDN](NETWORK-ARCHITECTURE.md). Premières sources réseau publiées, aucune validation sur casque.


| Programme testeurs | Préversions et signalement automatique | v0.1.6-test.1 attend la recette hors ligne; v0.1.7-vr-test.1 attend compilation C++ et smoke test. Collecteur et récepteur en développement; non compilés/non déployés. Dernière release publiée : aucune vérifiée au 29 novembre 2026. Voir [PROGRAMME-TESTEURS.md](PROGRAMME-TESTEURS.md) et [récepteur](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/Services/report-api/README.md) |

Le correctif de lancement Windows v0.1.7 ajoute la sélection écran PC, SteamVR ou Meta Quest Link pour Nexus City et VRTest, ainsi que le diagnostic OpenXR. Compilation Win64 et recette Quest 3 en attente. [Recette du lanceur](INSTALLATION-WINDOWS.md#lanceur-windows-v017).
