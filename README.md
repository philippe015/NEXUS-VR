# NEXUS VR — PROJECT NEXUS

Projet de jeu PCVR à monde ouvert, développé avec Unreal Engine 5.

**Statut : v0.1.5-dev — transfert volontaire de point de reprise, sources publiées, compilation à effectuer. Aucun exécutable ni test VR disponible.**

- Windows 11 x64, Meta Quest 3, OpenXR.
- Exploration immersive, interactions physiques, environnement photoréaliste.
- C++ / Blueprints, optimisation prioritaire de la fluidité.
- Installateur Windows prévu : NEXUS-VR-Setup.exe.
- Les versions publiques validées seront publiées dans [Releases](https://github.com/philippe015/NEXUS-VR/releases).

## Site et suivi
[Site du projet](https://philippe015.github.io/NEXUS-VR/) · [Feuille de route](ROADMAP.md) · [Signalement des anomalies](https://github.com/philippe015/NEXUS-VR/issues).

## Compilation et validation Windows
[Procédure de validation v0.1.5-dev](VALIDATION-WINDOWS.md) · [Script PowerShell de compilation](Scripts/Build-NexusVR.ps1). Le module indépendant de classement a été revérifié (17 assertions réussies) ; aucun build Unreal ni essai casque effectué. La migration automatique reste suspendue à la recette du prototype.

## Développement
Les premières sources C++ du prototype OpenXR sous Unreal Engine 5.6 sont disponibles : locomotion optionnelle, téléportation, rotation par crans, contrôleurs et saisie physique. Une arène native de 16 × 16 m, trois objets manipulables, des repères de mains et un script Python de création du niveau et des commandes ont été ajoutés. Le script doit encore être exécuté dans Unreal Editor ; aucun asset binaire généré n’est livré. Voir le [guide de développement Windows](DEVELOPMENT-WINDOWS.md). La compilation Windows et les tests sur casque restent à effectuer. Les ressources tierces seront intégrées selon leurs licences.

## Multijoueur — NEXUS Distributed Network
Architecture proposée : chaque joueur peut héberger volontairement une partie, sélection et migration d’hôte, réplication par proximité et recherche sur les secteurs distribués. Premières sources réseau publiées : partie LAN à deux joueurs, poses VR à 20 Hz visés, objets répliqués et saisie arbitrée par l’hôte. Non compilées et non testées. [Guide de test multijoueur](MULTIPLAYER-TEST.md). [Architecture NDN](NETWORK-ARCHITECTURE.md) · [Présentation sur le site](https://philippe015.github.io/NEXUS-VR/#reseau).

[Menu VR et découverte LAN](LAN-MENU.md) : OnlineSubsystemNull, navigation Solo/Héberger/Rechercher/Rejoindre, ping et nom du joueur. Non compilé. Connexion Internet encore à développer. [Sélection intelligente d’hôte](HOST-SELECTION.md) : classement des sessions LAN existantes par ping, P95 du temps entre ticks et RAM libre ; refus des nouvelles admissions en surcharge. 17 assertions C++ indépendantes réussies, intégration Unreal non compilée.

[Reprise volontaire d’hôte](HOST-MIGRATION.md) : sauvegarde locale transmise au client volontaire, restauration expérimentale des trois objets et de la position du successeur. Arrêt et reconnexion manuels ; aucune garantie d’autorité exclusive. Intégration Unreal non compilée.

FR / EN · Philou Cyberpunk
