# NEXUS VR v0.1.6 — préversion Windows 11 x64

**Statut : scripts de fabrication publiés, installateur non construit et non testé sous Windows.**

## Fabrication (sur une machine Windows, pas Manjaro)
Installer Unreal Engine 5.9, Visual Studio 2022 avec les outils C++ pour jeux et le SDK Windows compatible, Git, GitHub CLI (uniquement pour publier) et [Inno Setup 6.3+](https://jrsoftware.org/isdl.php). Vérifier que les versions du SDK et de MSVC sont acceptées par UnrealBuildTool. Prévoir suffisamment d'espace disque. Utiliser un clone propre du dépôt, ne pas effacer un projet de développement existant.

```powershell
git clone https://github.com/philippe015/NEXUS-VR.git
cd NEXUS-VR
.\Scripts\Build-WindowsInstaller.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.9"
```

Le script fabrique le paquet Win64 Development avec les cartes VRTest et NexusCity, puis utilise Inno Setup pour créer NEXUS-VR-Setup.exe, SHA256SUMS.txt et build-info.json dans Saved/NexusWindowsRelease/<date>. Les scripts n'ont pas encore été exécutés sous Windows. Toute erreur doit être corrigée avant diffusion. Si Inno Setup est installé ailleurs, passer -InnoCompiler avec le chemin absolu de ISCC.exe.

## Installation et recette
Sur Windows 11 x64, vérifier le SHA-256 du fichier et exécuter NEXUS-VR-Setup.exe. Il installe le paquet complet, propose un raccourci Bureau, crée deux entrées du menu Démarrer et une désinstallation. Le programme demande les droits administrateur pour installer dans Program Files et exécuter les prérequis Unreal s'ils sont inclus au chemin attendu. Si le runtime Visual C++ manque, installer le redistribuable Microsoft officiel. L'installateur de test n'est pas signé : vérifier la provenance et le hachage; ne pas désactiver les protections Windows.

Tester sur Windows :
- installation et désinstallation (conserver les sauvegardes utilisateur);
- démarrage de Nexus City sans casque; ZQSD, souris, clic gauche, Maj, Espace et Ctrl;
- chargement de VRTest et NexusCity; journaux, absence de crash;
- ensuite, séparément, OpenXR et Quest 3 via un runtime PCVR valide;
- multijoueur LAN et performances sur matériel réel.

## Publication après installation, lancement et désinstallation réussis
```powershell
gh auth login
.\Scripts\Publish-WindowsInstaller.ps1 -Output "CHEMIN_DU_DOSSIER_DE_SORTIE" -DesktopTestPassed
```
Le dossier est affiché par le script de fabrication. Le script vérifie les hachages et que le commit de construction est publié sur main; il crée une préversion GitHub avec les trois fichiers. Ne pas utiliser -DesktopTestPassed sans avoir réalisé les essais. Ne pas réutiliser une étiquette existante; pour une nouvelle tentative validée passer -Tag v0.1.6-windows-test.2. Les fonctions VR, Quest 3, LAN et performances restent à valider séparément.

[Releases](https://github.com/philippe015/NEXUS-VR/releases) · [Matrice de validation](VALIDATION-WINDOWS.md)
