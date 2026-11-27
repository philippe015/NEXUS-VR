# NEXUS VR v0.1-dev — démarrage Windows 11

État : code source expérimental, non compilé. Ce guide s'adresse au développeur, pas au joueur. Aucun fichier .umap ou .uasset n'est fourni actuellement.

## Prérequis

- Unreal Engine 5.6 (Epic Games Launcher), Visual Studio 2022 avec développement de jeux en C++ et Windows SDK compatible UE 5.6.
- Meta Quest 3 connecté au PC avec Quest Link ou Air Link. Choisir le runtime OpenXR actif (Meta Quest Link, ou SteamVR pour le test correspondant), puis lancer la session PCVR. Un seul runtime actif à la fois.
- Cloner le dépôt ou télécharger les sources. Ouvrir NexusVR.uproject et accepter la compilation si proposée. En cas d'échec, générer les fichiers Visual Studio via le menu contextuel du .uproject et compiler NexusVREditor / Development Editor / Win64.


## Démarrage accéléré v0.1.1-dev (nouvelle méthode)

Les étapes manuelles de la section suivante restent une solution de secours. La nouvelle méthode génère une salle de 16 × 16 m en C++, une table, trois objets physiques et deux repères de mains. Elle utilise un mode de jeu natif sans Blueprint obligatoire. La génération et la compilation n'ont pas été exécutées dans Unreal Engine.

1. Compiler le projet sous UE 5.6 avec Visual Studio 2022 et ouvrir l'éditeur. Si le niveau par défaut n'existe pas encore, ouvrir un niveau vide. Vérifier que Python Editor Script Plugin et Editor Scripting Utilities sont actifs.
2. Sauvegarder tout travail en cours. Dans la console Python de l'éditeur, exécuter (adapter le chemin) :
   `py "C:/NEXUS-VR/Scripts/setup_vr_test.py"`
3. Vérifier que /Game/NexusVR/Maps/VRTest et /Game/NexusVR/Input/IMC_NexusVR sont créés, ainsi que six Input Actions. Le script ne remplace pas les assets existants ; si une exécution échoue après création partielle, contrôler et corriger les assets générés avant de relancer.
4. Fermer puis relancer l'éditeur pour que le runtime OpenXR découvre le contexte d'entrée déclaré dans DefaultInput.ini. Vérifier Project Settings > Engine > Enhanced Input > Default Mapping Contexts (IMC_NexusVR). La classe native ajoute le contexte au joueur. En cas d'absence de commandes, inspecter les logs OpenXR et les clés du contexte dans l'éditeur.
5. Ouvrir VRTest, vérifier le mode de jeu NexusVRGameMode, puis lancer VR Preview avec le Quest 3 connecté au PC. La téléportation est autorisée sur le sol explicitement marqué NexusTestFloor même sans navmesh ; les autres surfaces nécessitent une projection de navigation. Les grips analogiques saisissent à 55 % et relâchent sous 35 %.
6. Les sphères des mains sont de simples repères, pas des mains animées. Le terrain n'est pas encore photoréaliste. Vérifier les collisions, l'éclairage, les commandes et la fluidité, notamment le déplacement physique room-scale non résolu.

Le package Windows ne pourra être construit qu'après génération et sauvegarde du niveau et des assets, compilation et test. Aucun installateur n'est fourni à ce stade.

## Créer les ressources de test dans l'éditeur (méthode manuelle de secours)

1. Créer un niveau Basic, l'enregistrer sous /Game/Maps/VRTest. Ajouter un PlayerStart dont la capsule ne traverse pas le sol. Ajouter une Nav Mesh Bounds Volume couvrant le sol, construire la navigation et vérifier avec P.
2. Créer un Blueprint dérivé de NexusVRCharacter nommé BP_NexusVRCharacter. Dans Class Defaults, conserver Smooth Movement désactivé pour le premier essai. Les composants LeftHand et RightHand représentent les poses des contrôleurs : ajouter à chacun un Static Mesh (par exemple une petite sphère, sans collision) comme repère visuel. Aucune animation de doigts n'est fournie.
3. Créer les Input Actions suivantes dans /Game/Input et un Input Mapping Context IMC_NexusVR. Les trois axes sont Axis1D, les autres Digital (bool). Configurer les entrées indiquées ci-dessous, puis assigner chaque action et le Mapping dans les Class Defaults du Blueprint.

| Action | Type | Oculus Touch / Quest |
|---|---|---|
| IA_MoveForward | Axis1D | Left Thumbstick Y |
| IA_MoveRight | Axis1D | Left Thumbstick X |
| IA_Turn | Axis1D | Right Thumbstick X |
| IA_LeftGrip | Digital | Left Grip Axis (Down, seuil 0.5) |
| IA_RightGrip | Digital | Right Grip Axis (Down, seuil 0.5) |
| IA_Teleport | Digital | Right A Click |

Pour les axes de déplacement, ajouter un Dead Zone de 0.2. Si nécessaire, inverser l'axe Y avec Negate après essai. Pour chaque grip, vérifier le déclenchement et le relâchement dans le runtime OpenXR. Les profils de contrôleurs non Quest ne sont pas validés.

4. Créer BP_NexusGameMode dérivé de GameModeBase et sélectionner BP_NexusVRCharacter comme Default Pawn Class. Dans World Settings du niveau, choisir ce GameMode. Dans Project Settings > Maps & Modes, définir aussi ce GameMode et VRTest comme Game Default Map. Enregistrer les modifications.
5. Placer des cubes légers sur une table, activer Simulate Physics, utiliser le profil de collision PhysicsActor (Object Type PhysicsBody) et ajouter le **Component Tag** NexusGrabbable sur le composant StaticMesh. Masse <= 25 kg. Désactiver la collision avec Pawn si les objets bloquent le joueur. Ne pas taguer les objets fixes.
6. Vérifier que le plugin OpenXR est actif, que le casque est en suivi au sol (tracking origin Floor) et que le runtime PCVR est actif. Lancer VR Preview. Si la hauteur est incorrecte, vérifier l'origine au sol et la position du PlayerStart. Ne pas tester dans une zone réelle encombrée.

## Commandes du prototype

- Stick droit : rotation par crans de 30 degrés.
- Bouton A droit : téléportation sur une surface navigable visée avec le contrôleur droit (rayon droit, sans aperçu pour ce lot).
- Grip gauche / droit : saisir et relâcher un objet marqué, séparément.
- Stick gauche : déplacement relatif à l'orientation de la tête, seulement si Smooth Movement est activé.

## Contrôles à effectuer sur casque

| Test | Résultat attendu |
|---|---|
| Casque et contrôleurs | Suivi correct, hauteur du sol cohérente |
| Rotation | Un cran par déflexion du stick, aucun passage à travers un mur |
| Téléportation | Sol navigable uniquement, pas de destination bloquée ni de téléportation avec un objet tenu |
| Saisie | Chaque main saisit et relâche indépendamment, un même objet ne peut être saisi par deux mains |
| Perte de suivi | Relâchement de l'objet |
| Fluidité | Relever stat unit et stat fps, viser 72 Hz sans promettre le résultat |

Limites connues : pas de recentrage de la capsule sur le déplacement physique room-scale, pas de prévisualisation de téléportation, pas de garde complète contre les obstacles à hauteur de tête, pas de retour haptique, pas de vrais modèles de mains (repères sphériques seulement) ni terrain final. Rester dans une aire de test dégagée. Ces points doivent être traités avant distribution publique.

## Compilation et packaging

Après les tests, choisir Platforms > Windows > Package Project (Development d'abord), en incluant VRTest dans les maps à cuire. Vérifier sur un PC sans éditeur Unreal et avec un runtime OpenXR. L'installateur .exe reste à développer après validation du package.
