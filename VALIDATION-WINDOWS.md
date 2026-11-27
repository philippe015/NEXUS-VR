# Validation Windows — NEXUS VR v0.1.5-dev

Statut : les 17 assertions du module indépendant NexusHostPolicy ont été exécutées avec succès sur Linux GCC 14.2.0, options C++17, Wall, Wextra, Werror, pedantic. Blobs contrôlés : 9dda9573d20ebcb67057c9a3d187245a605ce062 et 674986ae35cede11d9244ebd705b859da7e75aa0. L'environnement de contrôle ne dispose ni d'Unreal Engine 5.6, ni de Windows, ni du casque : aucune compilation du jeu, aucun packaging et aucun test VR effectués.

## Compilation locale (Windows 11)
Installer UE 5.6 et Visual Studio 2022 avec la charge Développement de jeux en C++, Windows SDK compatible. Extraire ou cloner le dépôt dans un dossier accessible en écriture. Depuis sa racine dans PowerShell :
```powershell
.\Scripts\Build-NexusVR.ps1 -Stage Check
.\Scripts\Build-NexusVR.ps1 -Stage Editor
```
Si Unreal est dans un autre dossier, passer -EngineRoot "D:\Epic Games\UE_5.6". Ne pas contourner la politique de sécurité PowerShell globale. Si un script téléchargé est bloqué, vérifier son contenu puis débloquer uniquement ce fichier via ses propriétés Windows.

Ouvrir NexusVR.uproject. Dans l'éditeur, exécuter le script Scripts/setup_vr_test.py via la commande py avec son chemin absolu. Vérifier les 7 actions, IMC_NexusVR, le niveau VRTest, deux PlayerStart et le mode de jeu natif. Sauvegarder et redémarrer l'éditeur. Tester VR Preview. Fermer l'éditeur avant packaging :
```powershell
.\Scripts\Build-NexusVR.ps1 -Stage Package
```
Le script vérifie la présence des assets, lance UAT et recherche NexusVR.exe dans le résultat. Les journaux sont sous Saved/NexusBuild. Le package Development n'est pas un installateur. Si une étape échoue, ne pas passer à la suivante.

## Matrice de recette (à remplir sur matériel réel)
| ID | Essai | Critère | État |
|---|---|---|---|
| B01 | Build Editor | Code retour 0 | À faire |
| B02 | Génération assets | Carte + 7 actions + contexte sauvés | À faire |
| B03 | Package Win64 Development | Exécutable généré | À faire |
| V01 | Quest 3 OpenXR | Suivi tête et mains, hauteur sol correcte | À faire |
| V02 | Locomotion | Téléportation et rotation sans traverser les murs | À faire |
| V03 | Objets | Saisie, relâchement et perte de suivi | À faire |
| N01 | LAN | Deux PC même build, partie découverte et jointe | À faire |
| N02 | Réplication | Poses et objets sans doublons, saisie exclusive | À faire |
| N03 | Admission | Hôte surchargé refuse les nouvelles connexions | À faire |
| N04 | Reprise volontaire | Sauvegarde confirmée, ancien hôte arrêté, 3 objets restaurés | À faire |
| N05 | Échecs | Absence volontaire, rupture réseau, données invalides | À faire |
| P01 | Fluidité | FPS et temps CPU/GPU relevés sur chacun des PC, viser 72 Hz | À faire |

Consulter LAN-MENU.md, MULTIPLAYER-TEST.md, HOST-SELECTION.md et HOST-MIGRATION.md. Utiliser un réseau local de confiance uniquement, aucune exposition Internet. En cas de bug, relever le commit, matériel, runtime OpenXR, étape, message d'erreur et joindre un extrait de journal sans secrets ni données personnelles.

La migration automatique v0.1.6 reste suspendue à la validation de ces bases. Aucun exécutable n'est présenté comme disponible à ce stade.
