# NEXUS VR — PROJECT NEXUS

Projet de jeu PCVR à monde ouvert, développé avec Unreal Engine 5.

**Téléchargement Windows** — L’installateur corrigé est construit. La préversion GitHub attend la recette hors ligne sur un Windows 11 sans outils de développement. L’Acer utilise l’édition Famille, où Windows Sandbox est indisponible. [Guide de recette](INSTALLATION-WINDOWS.md#recette-hors-ligne-et-clavier-azerty)

**Statut v0.1.6-dev** — Nexus City jouable sans casque dans l’éditeur Linux. Le jeu Win64 a compilé et les deux cartes ont passé la cuisson sous Unreal Engine 5.9.0. La recette Windows de diffusion et les essais Quest 3 restent à terminer.

- Windows 11 x64, Meta Quest 3, OpenXR.
- Exploration immersive, interactions physiques, environnement photoréaliste.
- C++ / Blueprints, optimisation prioritaire de la fluidité.
- Le paquet Win64 corrigé a chargé Nexus City et VRTest en D3D12 sans casque sur l’Acer Nitro. Les journaux ne signalent plus d’usage ISM manquant pour les matériaux de Nexus City.
- Le 28 novembre 2026, l’utilisateur a confirmé les 11 essais Windows 11 sur son Acer Nitro, dont l’installation, le parcours AZERTY et le pavillon 03. [Rapport v0.1.6](VALIDATION-016.md#validation-utilisateur-sous-windows-11--28-novembre-2026)
- Les versions publiques validées seront publiées dans [Releases](https://github.com/philippe015/NEXUS-VR/releases).

## Site et suivi
[Site du projet](https://philippe015.github.io/NEXUS-VR/) · [Feuille de route](ROADMAP.md) · [Signalement des anomalies](https://github.com/philippe015/NEXUS-VR/issues).

## Compilation et validation Windows

Sur Windows 11 x64, le moteur installé correspond à la version d’enregistrement des cartes Nexus City et VRTest, Unreal Engine 5.9.0 (CL 60738873). Turnkey 5.9 valide le SDK Win64 10.0.26100.0 et la cible éditeur s’est compilée avec MSVC v143. Les essais du paquet Windows sont suivis dans le [guide de reprise Windows](REPRISE-WINDOWS.md).

[Procédure de validation Windows](VALIDATION-WINDOWS.md) · [Script PowerShell de compilation](Scripts/Build-NexusVR.ps1). Le module indépendant de classement a été revérifié (17 assertions réussies). La migration automatique reste suspendue à la recette du prototype.

## Développement
Le prototype OpenXR comprend une arène de 16 × 16 m, la téléportation, la rotation par crans et la saisie physique avec les contrôleurs. Les scripts Python de préparation créent les cartes manquantes et préservent les cartes existantes.

### v0.1.7 — préparation VR
La branche [`vr-0.1.7`](https://github.com/philippe015/NEXUS-VR/tree/vr-0.1.7) prépare Meta Quest 3/OpenXR et SteamVR. MCP a régénéré dans une copie isolée puis vérifié l’asset IMC: 14 mappings uniques, sept actions pour Oculus Touch et Valve Index. Un prototype C++ ajoute des mains stylisées 3D, leur fermeture visuelle lors de la saisie et un arc de téléportation avec marqueur de destination. Les tests statiques OpenXR/runtime passent; le C++ n’a pas été compilé. Le pavillon actuel ne contient pas de portes interactives. Réglages de qualité, confort complet, essais en jeu et essais casque restent à faire. Aucun objectif 72/90 FPS n’est déclaré validé. Le mode AZERTY/souris reste conservé. Voir [plan VR](VR-ROADMAP-017.md) et [AGENTS.md](AGENTS.md).

### Essayer Nexus City

Ouvrir `/Game/NexusVR/Maps/NexusCity` dans Unreal Editor 5.9 et lancer **Jouer**. Sans casque, utiliser **ZQSD** pour se déplacer et la **souris** pour viser. Maintenir le **clic gauche** sur un module de l’atelier pour le saisir, puis relâcher le bouton pour le lâcher. Les touches **W** et **A** fonctionnent aussi pour les claviers QWERTY. En solo, maintenir **Maj gauche** pour courir, appuyer sur **Espace** pour sauter et maintenir **Ctrl gauche** pour s’accroupir. Le pavillon 03 de Nexus City est accessible à pied depuis le trottoir nord. [Rapport technique v0.1.6](VALIDATION-016.md).

Une fois le paquet Windows construit, la commande prévue pour lancer la ville sans casque est `Scripts/Start-NexusVR.ps1 -Exe <chemin-vers-NexusVR.exe> -Mode Solo -SoloMap NexusCity -Desktop`. Les sessions LAN et les points de reprise existants utilisent la carte `VRTest`.

## Multijoueur — NEXUS Distributed Network
Architecture proposée : chaque joueur peut héberger volontairement une partie, sélection et migration d’hôte, réplication par proximité et recherche sur les secteurs distribués. Premières sources réseau publiées : partie LAN à deux joueurs, poses VR à 20 Hz visés, objets répliqués et saisie arbitrée par l’hôte. Les essais multijoueurs restent à effectuer. [Guide de test multijoueur](MULTIPLAYER-TEST.md). [Architecture NDN](NETWORK-ARCHITECTURE.md) · [Présentation sur le site](https://philippe015.github.io/NEXUS-VR/#reseau).

[Menu VR et découverte LAN](LAN-MENU.md) : OnlineSubsystemNull, navigation Solo/Héberger/Rechercher/Rejoindre, ping et nom du joueur. Essais LAN en attente. Connexion Internet encore à développer. [Sélection intelligente d’hôte](HOST-SELECTION.md) : classement des sessions LAN existantes par ping, P95 du temps entre ticks et RAM libre ; refus des nouvelles admissions en surcharge. 17 assertions C++ indépendantes réussies, intégration réseau à valider.

[Reprise volontaire d’hôte](HOST-MIGRATION.md) : sauvegarde locale transmise au client volontaire, restauration expérimentale des trois objets et de la position du successeur. Arrêt et reconnexion manuels ; aucune garantie d’autorité exclusive. Reprise sur deux machines à valider.

FR / EN · Philou Cyberpunk
