# NEXUS VR — PROJECT NEXUS

Projet de jeu PCVR à monde ouvert, développé avec Unreal Engine 5.

**Dernière préversion publiée : aucune.** Le candidat `v0.1.6-windows-test.1` est préparé, mais la recette hors ligne sur Windows 11 sans Unreal Engine ni Visual Studio n’est pas terminée. Il n’y a donc pas encore de lien de téléchargement public. [Voir les Releases GitHub](https://github.com/philippe015/NEXUS-VR/releases) · [Recette et critères](PROGRAMME-TESTEURS.md) · [Guide Windows](INSTALLATION-WINDOWS.md#recette-hors-ligne-et-clavier-azerty)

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

### v0.1.7 — correction de démarrage OpenXR en cours
Le signalement [#1](https://github.com/philippe015/NEXUS-VR/issues/1) décrit un lancement SteamVR qui reste sur l’écran PC. L’audit du code a trouvé une détection XR figée lors de la possession, un délai de diagnostic terminal à 30 s et un lanceur qui cessait d’observer après l’échec initial. Le correctif local maintient les contrôles VR lorsqu’ils sont demandés, réévalue la stéréo au fil du jeu, affiche un diagnostic et continue à détecter une initialisation tardive. Les tests statiques passent. La compilation C++ est suspendue : la RAM disponible mesure 1,49 Gio (90 % utilisée; 3,43 Gio de mémoire virtuelle disponible), ce qui laisse trop peu de marge pour une fabrication UE sur 16 Gio. Le GPU RTX 4060 Laptop est à 47 °C; CPU et température CPU non mesurables dans cette session. SteamVR, OpenXR et Quest 3 restent non validés sur casque. La source installée et ses journaux n’étaient pas accessibles pour corréler le repro au binaire exact. Voir le [plan VR](VR-ROADMAP-017.md).

Un collecteur d’incidents avec consentement révocable et file anonymisée, désactivé par défaut, est en cours d’ajout. Le récepteur Cloudflare de référence n’est ni déployé ni testé de bout en bout; aucun rapport automatique n’est transmis. [Architecture et état du récepteur](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/Services/report-api/README.md).


### Lanceur Windows et diagnostic OpenXR

Le lanceur de développement propose l’écran PC, SteamVR et Meta Quest Link pour Nexus City et VRTest. Le paquet et le Quest 3 restent à vérifier sur Windows. [Parcours de validation](INSTALLATION-WINDOWS.md#lanceur-windows-v017).

### Essayer Nexus City

Ouvrir `/Game/NexusVR/Maps/NexusCity` dans Unreal Editor 5.9 et lancer **Jouer**. Sans casque, utiliser **ZQSD** pour se déplacer et la **souris** pour viser. Maintenir le **clic gauche** sur un module de l’atelier pour le saisir, puis relâcher le bouton pour le lâcher. Les touches **W** et **A** fonctionnent aussi pour les claviers QWERTY. En solo, maintenir **Maj gauche** pour courir, appuyer sur **Espace** pour sauter et maintenir **Ctrl gauche** pour s’accroupir. Le pavillon 03 de Nexus City est accessible à pied depuis le trottoir nord. [Rapport technique v0.1.6](VALIDATION-016.md).

Une fois le paquet Windows construit, la commande prévue pour lancer la ville sans casque est `Scripts/Start-NexusVR.ps1 -Exe <chemin-vers-NexusVR.exe> -Mode Solo -SoloMap NexusCity -Desktop`. Les sessions LAN et les points de reprise existants utilisent la carte `VRTest`.

## Multijoueur — NEXUS Distributed Network
Architecture proposée : chaque joueur peut héberger volontairement une partie, sélection et migration d’hôte, réplication par proximité et recherche sur les secteurs distribués. Premières sources réseau publiées : partie LAN à deux joueurs, poses VR à 20 Hz visés, objets répliqués et saisie arbitrée par l’hôte. Les essais multijoueurs restent à effectuer. [Guide de test multijoueur](MULTIPLAYER-TEST.md). [Architecture NDN](NETWORK-ARCHITECTURE.md) · [Présentation sur le site](https://philippe015.github.io/NEXUS-VR/#reseau).

[Menu VR et découverte LAN](LAN-MENU.md) : OnlineSubsystemNull, navigation Solo/Héberger/Rechercher/Rejoindre, ping et nom du joueur. Essais LAN en attente. Connexion Internet encore à développer. [Sélection intelligente d’hôte](HOST-SELECTION.md) : classement des sessions LAN existantes par ping, P95 du temps entre ticks et RAM libre ; refus des nouvelles admissions en surcharge. 17 assertions C++ indépendantes réussies, intégration réseau à valider.

[Reprise volontaire d’hôte](HOST-MIGRATION.md) : sauvegarde locale transmise au client volontaire, restauration expérimentale des trois objets et de la position du successeur. Arrêt et reconnexion manuels ; aucune garantie d’autorité exclusive. Reprise sur deux machines à valider.

FR / EN · Philou Cyberpunk
