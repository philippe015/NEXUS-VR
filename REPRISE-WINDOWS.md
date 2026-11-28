# Reprise de NEXUS VR v0.1.6 sur Windows 11

Le projet de référence est [philippe015/NEXUS-VR](https://github.com/philippe015/NEXUS-VR), branche `main`. Le pavillon 03 de Nexus City et la locomotion solo ont été validés sous Unreal Engine 5.9.0 sur Manjaro, en mode Jeu dans l’éditeur, sans casque. Aucun installateur Win64 n’a encore été construit. L’installation, le jeu empaqueté, la désinstallation, Quest 3 et SteamVR restent à tester.

## Préparer le poste

Utiliser Windows 11 x64, Unreal Engine **5.9.0** avec le support Win64, Visual Studio 2022 avec les outils C++ x64 et la charge de développement de jeux, un Windows SDK accepté par UnrealBuildTool et Inno Setup 6.3 ou plus récent. Installer Git et, pour publier, GitHub CLI. Vérifier la version réelle du moteur dans `Engine\Build\Build.version`. Utiliser un clone propre pour la fabrication et un poste ou une machine virtuelle Windows propre, sans Unreal Engine, pour la recette d’installation hors ligne.

```powershell
git clone https://github.com/philippe015/NEXUS-VR.git
cd NEXUS-VR
git log -1 --oneline
git status --short
$engine = 'C:\Program Files\Epic Games\UE_5.9'
Get-Content (Join-Path $engine 'Engine\Build\Build.version')
.\Scripts\Build-NexusVR.ps1 -Stage Check -EngineRoot $engine
```

Lire [AGENTS.md](AGENTS.md) et [INSTALLATION-WINDOWS.md](INSTALLATION-WINDOWS.md). Si Inno Setup n’est pas détecté, fournir le chemin absolu de `ISCC.exe` avec `-InnoCompiler`. Les modifications Manjaro de `Config/DefaultEngine.ini` et `VRTest.umap` ont été sauvegardées localement et restent hors de cette reprise Windows.

## Compiler et fabriquer

Fermer Unreal Editor avant de compiler. Garder `-MaxParallelActions=2 -NoUBA -NoUBALocal`, limiter la charge des shaders et surveiller RAM, CPU, température et VRAM. Si l’éditeur était ouvert pour Codex, le relancer après la compilation avec `-ModelContextProtocolStartServer -ModelContextProtocolPort=8000` et vérifier que le MCP du bon projet répond.

```powershell
.\Scripts\Build-WindowsInstaller.ps1 -EngineRoot $engine
```

Le script appelle Unreal Automation Tool pour construire et cuire `VRTest` et `NexusCity`, puis Inno Setup pour fabriquer `NEXUS-VR-Setup.exe`. La génération échoue si le paquet Win64 ne contient pas `Engine\Extras\Redist\en-us\vc_redist.x64.exe`. Inno installe ce redistribuable Visual C++ inclus. Conserver le dossier de sortie affiché par le script, le SHA-256, le fichier `build-info.json` et les journaux locaux. Ne pas ajouter à Git les binaires, caches, journaux, identifiants ou sauvegardes.

## Tester puis publier

1. Vérifier l’empreinte avec `Get-FileHash -Algorithm SHA256 -LiteralPath <chemin-exe>` et la comparer à `SHA256SUMS.txt`.
2. Sur Windows 11 x64 propre, tester l’installation hors ligne, lancer **Nexus City - Desktop** depuis le raccourci et vérifier le pavillon 03, ZQSD, la souris, la saisie et la locomotion solo. Fermer le jeu, désinstaller, vérifier le retrait du programme et des raccourcis ainsi que la conservation des sauvegardes utilisateur.
3. Effectuer séparément la [recette Quest 3 et OpenXR](INSTALLATION-WINDOWS.md#recette-quest-3-et-openxr) avec Meta Quest Link puis SteamVR. Consigner les versions et résultats réels. Les tests sans casque ne valident pas les deux runtimes.
4. Après les trois tests Windows sans casque réussis, vérifier que le commit de fabrication est publié sur `main`, puis créer la préversion avec le script ci-dessous. Si le tag existe déjà, vérifier la release et ne pas écraser les fichiers.

```powershell
gh auth status
.\Scripts\Publish-WindowsInstaller.ps1 -Output '<dossier-de-sortie>' -Tag v0.1.6-windows-test.1 -DesktopTestPassed
```

Vérifier la présence de l’installateur et de son SHA-256 dans GitHub Releases. Mettre ensuite à jour le README, la feuille de route et le site dans `docs/` avec le lien de téléchargement réel et les essais effectués. Publier les corrections par des commits explicatifs en français avec un push ordinaire. Si un test échoue, conserver les preuves et corriger avant de publier la préversion.
