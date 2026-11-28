# NEXUS VR — PROJECT NEXUS

Projet de jeu PCVR à monde ouvert, développé avec Unreal Engine 5.

**Statut : v0.1.6-dev — éditeur Linux compilé sous Unreal Engine 5.9.0, avec une première ville jouable sans casque. La validation Windows et Quest 3 reste à faire.**

- Windows 11 x64, Meta Quest 3, OpenXR.
- Exploration immersive, interactions physiques, environnement photoréaliste.
- C++ / Blueprints, optimisation prioritaire de la fluidité.
- Installateur Windows de test : scripts de fabrication et de publication disponibles ([guide Windows](INSTALLATION-WINDOWS.md)). Aucun EXE construit ou validé à ce stade.
- Les versions publiques validées seront publiées dans [Releases](https://github.com/philippe015/NEXUS-VR/releases).

## Site et suivi
[Site du projet](https://philippe015.github.io/NEXUS-VR/) · [Feuille de route](ROADMAP.md) · [Signalement des anomalies](https://github.com/philippe015/NEXUS-VR/issues).

## Compilation et validation Windows

Sur Windows 11 x64, les en-têtes de Nexus City et de VRTest ont été vérifiés dans un clone isolé. Les deux cartes ont été enregistrées avec Unreal Engine 5.9.0 (CL 60738873). La rétrogradation vers le moteur 5.8.4 installé est écartée. Le SDK Win64 10.0.22621.0 est désormais validé par Turnkey sous 5.8.4. Sa validation sous 5.9 reste à faire. La fabrication reprend avec un moteur 5.9.0 correspondant et les outils décrits dans le [guide de reprise Windows](REPRISE-WINDOWS.md).

[Procédure de validation Windows](VALIDATION-WINDOWS.md) · [Script PowerShell de compilation](Scripts/Build-NexusVR.ps1). Le module indépendant de classement a été revérifié (17 assertions réussies). La migration automatique reste suspendue à la recette du prototype.

## Développement
Le prototype OpenXR comprend une arène de 16 × 16 m, la téléportation, la rotation par crans et la saisie physique avec les contrôleurs. Les scripts Python de préparation créent les cartes manquantes et préservent les cartes existantes.

### Essayer Nexus City

Ouvrir `/Game/NexusVR/Maps/NexusCity` dans Unreal Editor 5.9 et lancer **Jouer**. Sans casque, utiliser **ZQSD** pour se déplacer et la **souris** pour viser. Maintenir le **clic gauche** sur un module de l’atelier pour le saisir, puis relâcher le bouton pour le lâcher. Les touches **W** et **A** fonctionnent aussi pour les claviers QWERTY. En solo, maintenir **Maj gauche** pour courir, appuyer sur **Espace** pour sauter et maintenir **Ctrl gauche** pour s’accroupir. Le pavillon 03 de Nexus City est accessible à pied depuis le trottoir nord. [Rapport technique v0.1.6](VALIDATION-016.md).

Une fois le paquet Windows construit, la commande prévue pour lancer la ville sans casque est `Scripts/Start-NexusVR.ps1 -Exe <chemin-vers-NexusVR.exe> -Mode Solo -SoloMap NexusCity -Desktop`. Les sessions LAN et les points de reprise existants utilisent la carte `VRTest`.

## Multijoueur — NEXUS Distributed Network
Architecture proposée : chaque joueur peut héberger volontairement une partie, sélection et migration d’hôte, réplication par proximité et recherche sur les secteurs distribués. Premières sources réseau publiées : partie LAN à deux joueurs, poses VR à 20 Hz visés, objets répliqués et saisie arbitrée par l’hôte. Les essais multijoueurs restent à effectuer. [Guide de test multijoueur](MULTIPLAYER-TEST.md). [Architecture NDN](NETWORK-ARCHITECTURE.md) · [Présentation sur le site](https://philippe015.github.io/NEXUS-VR/#reseau).

[Menu VR et découverte LAN](LAN-MENU.md) : OnlineSubsystemNull, navigation Solo/Héberger/Rechercher/Rejoindre, ping et nom du joueur. Essais LAN en attente. Connexion Internet encore à développer. [Sélection intelligente d’hôte](HOST-SELECTION.md) : classement des sessions LAN existantes par ping, P95 du temps entre ticks et RAM libre ; refus des nouvelles admissions en surcharge. 17 assertions C++ indépendantes réussies, intégration réseau à valider.

[Reprise volontaire d’hôte](HOST-MIGRATION.md) : sauvegarde locale transmise au client volontaire, restauration expérimentale des trois objets et de la position du successeur. Arrêt et reconnexion manuels ; aucune garantie d’autorité exclusive. Reprise sur deux machines à valider.

FR / EN · Philou Cyberpunk
