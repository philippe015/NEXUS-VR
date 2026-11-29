# NEXUS VR — PROJECT NEXUS

Projet de jeu PCVR à monde ouvert, développé avec Unreal Engine 5.

**Cible VR** — SteamVR via OpenXR sur Unreal Engine 5.9.0. Mode écran PC conservé. Quest 3 validé via SteamVR sur test.2 et test.3 par le testeur. Valve Index, HTC Vive, Pico et Pimax restent à essayer. [Plan VR](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/VR-ROADMAP-017.md#orientation-steamvr-permanente-et-candidat-test4).

**Dernière préversion expérimentale v0.1.7-vr-test.4 — SteamVR / OpenXR, Windows 11 x64 (29 novembre 2026)** · [Télécharger NEXUS-VR-Setup.exe](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.4/NEXUS-VR-Setup.exe) · [SHA-256](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.4/SHA256SUMS.txt) · [Notes et limites](https://github.com/philippe015/NEXUS-VR/releases/tag/v0.1.7-vr-test.4). Installateur non signé, 355 079 119 octets. SteamVR seul runtime VR ciblé, mains stylisées à cinq doigts articulés, saisie à deux mains et haptique. Compilation, installation et démarrage bureau vérifiés sur Acer Nitro. Les nouvelles interactions et le tonneau restent à vérifier au casque. Les versions précédentes sont conservées.

**Préversion Windows 11 x64 v0.1.7-vr-test.2 du 29 novembre 2026** · [Télécharger NEXUS-VR-Setup.exe](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.2/NEXUS-VR-Setup.exe) · [SHA-256](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.2/SHA256SUMS.txt) · [Notes et limites](https://github.com/philippe015/NEXUS-VR/releases/tag/v0.1.7-vr-test.2). Locomotion VR configurable et sélection OpenXR pour le processus du jeu. Version de référence validée physiquement sur Acer Nitro et Quest 3 via SteamVR pour le déplacement continu, la rotation, la téléportation et la saisie. Un incident ponctuel de la main droite avec un tonneau a disparu après réinitialisation via le menu. [Compte rendu](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/VR-ROADMAP-017.md#validation-physique-de-v017-vr-test2).

**Correctif expérimental v0.1.7-vr-test.3 du 29 novembre 2026** · [Télécharger NEXUS-VR-Setup.exe](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.3/NEXUS-VR-Setup.exe) · [SHA-256](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.3/SHA256SUMS.txt) · [Notes et limites](https://github.com/philippe015/NEXUS-VR/releases/tag/v0.1.7-vr-test.3). Récupération de saisie après perte de suivi. Démarrage bureau contrôlé. SteamVR confirmé sur Quest 3. Le tonneau peut encore perturber brièvement la main droite, avec récupération spontanée. Test.2 reste la référence VR.

**Version précédente Windows 11 x64 v0.1.7-vr-test.1 du 29 novembre 2026** · [Télécharger NEXUS-VR-Setup.exe](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.1/NEXUS-VR-Setup.exe) · [SHA-256](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.7-vr-test.1/SHA256SUMS.txt) · [Notes et limites](https://github.com/philippe015/NEXUS-VR/releases/tag/v0.1.7-vr-test.1). Installateur non signé. Démarrage des deux cartes vérifié en mode écran. Test Quest 3 via Meta Quest Link confirmé pour le rendu, les contrôleurs, la rotation et la téléportation. SteamVR et le déplacement au stick gauche restent en échec dans cette version.

**Version précédente Windows 11 x64 (v0.1.6-windows-test.1) : [NEXUS-VR-Setup.exe](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.6-windows-test.1/NEXUS-VR-Setup.exe)** · [SHA256SUMS.txt](https://github.com/philippe015/NEXUS-VR/releases/download/v0.1.6-windows-test.1/SHA256SUMS.txt) · [Notes et limites](https://github.com/philippe015/NEXUS-VR/releases/tag/v0.1.6-windows-test.1). SHA-256 : `f546ba2f7cdfcff207817c19726140f88abed76e9a28bb5541f97519acce14de`. Préversion non signée; les 11 essais utilisateur sur l’Acer sont confirmés. La recette hors ligne sur Windows 11 propre sans outils de développement reste à faire. [Critères](PROGRAMME-TESTEURS.md) · [Guide Windows](INSTALLATION-WINDOWS.md#recette-hors-ligne-et-clavier-azerty).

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
La branche [`vr-0.1.7`](https://github.com/philippe015/NEXUS-VR/tree/vr-0.1.7) prépare Meta Quest 3/OpenXR et SteamVR. Le TEST CENTER est en développement dans le code C++: aperçu et anonymisation par défaut, exports JSON/TXT locaux et ouverture manuelle du formulaire GitHub. Les tests statiques passent; la compilation et les essais du menu dans le jeu restent à faire. La transmission automatique, désactivée par défaut, est en cours de développement et n’a pas été testée. Les limitations VR et les critères des préversions sont détaillés dans le [programme de test](PROGRAMME-TESTEURS.md) et le [plan VR](VR-ROADMAP-017.md).

Un collecteur d’incidents avec consentement révocable et file anonymisée, désactivé par défaut, est en cours d’ajout. Le récepteur Cloudflare de référence n’est ni déployé ni testé de bout en bout; aucun rapport automatique n’est transmis. [Architecture et état du récepteur](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/Services/report-api/README.md).

### Essayer Nexus City

Ouvrir `/Game/NexusVR/Maps/NexusCity` dans Unreal Editor 5.9 et lancer **Jouer**. Sans casque, utiliser **ZQSD** pour se déplacer et la **souris** pour viser. Maintenir le **clic gauche** sur un module de l’atelier pour le saisir, puis relâcher le bouton pour le lâcher. Les touches **W** et **A** fonctionnent aussi pour les claviers QWERTY. En solo, maintenir **Maj gauche** pour courir, appuyer sur **Espace** pour sauter et maintenir **Ctrl gauche** pour s’accroupir. Le pavillon 03 de Nexus City est accessible à pied depuis le trottoir nord. [Rapport technique v0.1.6](VALIDATION-016.md).

Une fois le paquet Windows construit, la commande prévue pour lancer la ville sans casque est `Scripts/Start-NexusVR.ps1 -Exe <chemin-vers-NexusVR.exe> -Mode Solo -SoloMap NexusCity -Desktop`. Les sessions LAN et les points de reprise existants utilisent la carte `VRTest`.

## Multijoueur — NEXUS Distributed Network
Architecture proposée : chaque joueur peut héberger volontairement une partie, sélection et migration d’hôte, réplication par proximité et recherche sur les secteurs distribués. Premières sources réseau publiées : partie LAN à deux joueurs, poses VR à 20 Hz visés, objets répliqués et saisie arbitrée par l’hôte. Les essais multijoueurs restent à effectuer. [Guide de test multijoueur](MULTIPLAYER-TEST.md). [Architecture NDN](NETWORK-ARCHITECTURE.md) · [Présentation sur le site](https://philippe015.github.io/NEXUS-VR/#reseau).

[Menu VR et découverte LAN](LAN-MENU.md) : OnlineSubsystemNull, navigation Solo/Héberger/Rechercher/Rejoindre, ping et nom du joueur. Essais LAN en attente. Connexion Internet encore à développer. [Sélection intelligente d’hôte](HOST-SELECTION.md) : classement des sessions LAN existantes par ping, P95 du temps entre ticks et RAM libre ; refus des nouvelles admissions en surcharge. 17 assertions C++ indépendantes réussies, intégration réseau à valider.

[Reprise volontaire d’hôte](HOST-MIGRATION.md) : sauvegarde locale transmise au client volontaire, restauration expérimentale des trois objets et de la position du successeur. Arrêt et reconnexion manuels ; aucune garantie d’autorité exclusive. Reprise sur deux machines à valider.

FR / EN · Philou Cyberpunk
