# NEXUS VR v0.1.6 — préversion Windows 11 x64

**Statut** — Installateur Win64 fabriqué avec Unreal Engine 5.9.0 (CL 60738873). Installation, chargement des deux cartes sans casque et désinstallation vérifiés sur le poste de développement. La recette hors ligne sur un poste Windows 11 sans outils de développement reste à terminer.

## Fabrication (sur une machine Windows, pas Manjaro)
Installer Unreal Engine 5.9.0, Visual Studio 2022 avec les outils C++ pour jeux et le SDK Windows compatible, Git, GitHub CLI (uniquement pour publier) et [Inno Setup 6.3+](https://jrsoftware.org/isdl.php). Vérifier que les versions du SDK et de MSVC sont acceptées par UnrealBuildTool. Prévoir suffisamment d'espace disque. Utiliser un clone propre du dépôt, ne pas effacer un projet de développement existant.

```powershell
git clone https://github.com/philippe015/NEXUS-VR.git
cd NEXUS-VR
.\Scripts\Build-WindowsInstaller.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.9"
```

Le script fabrique le paquet Win64 Development avec les cartes VRTest et NexusCity, puis utilise Inno Setup pour créer `NEXUS-VR-Setup.exe`, `SHA256SUMS.txt` et `build-info.json` dans `Saved/NexusWindowsRelease/<date>`. Le paramètre `-Output` permet de choisir un autre dossier. Si Inno Setup est installé ailleurs, passer `-InnoCompiler` avec le chemin absolu de `ISCC.exe`.

## Installation et recette
Sur Windows 11 x64, vérifier le SHA-256 du fichier et exécuter NEXUS-VR-Setup.exe. Il installe le paquet complet, propose un raccourci Bureau, crée deux entrées du menu Démarrer et une désinstallation. Le programme demande les droits administrateur pour installer dans Program Files et installer le redistribuable Microsoft Visual C++ x64 fourni par le staging Win64. La fabrication échoue si ce redistribuable est absent du paquet. L'installateur de test n'est pas signé : vérifier la provenance et le hachage; ne pas désactiver les protections Windows.

Tester sur Windows :
- sur un poste Windows 11 sans Unreal Engine et sans outils de développement, vérifier l’installation hors ligne, le lancement depuis le raccourci et la désinstallation en conservant les sauvegardes utilisateur;
- démarrage de Nexus City sans casque; ZQSD, souris, clic gauche, Maj, Espace et Ctrl;
- chargement de VRTest et NexusCity; journaux, absence de crash;
- ensuite, séparément, OpenXR et Quest 3 via un runtime PCVR valide;
- multijoueur LAN et performances sur matériel réel.

## Recette Quest 3 et OpenXR

Ces essais se font avec le paquet installé sur le PC Windows. Ils complètent la recette sans casque et disposent de leurs propres résultats.

1. Connecter le Quest 3 via Quest Link ou Air Link, préparer les contrôleurs et relever le runtime OpenXR actif dans le journal du jeu.
2. Lancer **VRTest – OpenXR** depuis le menu Démarrer. Vérifier le rendu dans les deux yeux, le suivi de la tête et des mains et la hauteur au sol. En cas d’écran noir, conserver le journal et le résultat observé pour chaque œil.
3. Vérifier chaque main séparément avec les grips. Saisir, déplacer et relâcher un objet, puis tester la téléportation et la rotation par crans. Vérifier que le jeu reste utilisable après avoir quitté puis repris la vue casque.
4. Refaire le parcours avec SteamVR comme runtime OpenXR actif, dans une session de jeu distincte. Consigner séparément les résultats Meta Quest Link et SteamVR avec la version du runtime, le mode de connexion et le commit du paquet.
5. Après fermeture du mode VR, relancer **Nexus City – Desktop** et vérifier les commandes AZERTY. Le contrôle des performances et du réseau fait l’objet d’essais distincts.

## Publication après installation, lancement et désinstallation réussis
```powershell
gh auth login
.\Scripts\Publish-WindowsInstaller.ps1 -Output "CHEMIN_DU_DOSSIER_DE_SORTIE" -DesktopTestPassed
```
Le dossier est affiché par le script de fabrication. Le script vérifie les hachages et que le commit de construction est publié sur main; il crée une préversion GitHub avec les trois fichiers. Ne pas utiliser -DesktopTestPassed sans avoir réalisé les essais. Ne pas réutiliser une étiquette existante; pour une nouvelle tentative validée passer -Tag v0.1.6-windows-test.2. Les fonctions VR, Quest 3, LAN et performances restent à valider séparément.

[Releases](https://github.com/philippe015/NEXUS-VR/releases) · [Matrice de validation](VALIDATION-WINDOWS.md)
