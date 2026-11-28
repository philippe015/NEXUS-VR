# Reprise de NEXUS VR v0.1.6 sur Windows 11

Le projet de référence est [philippe015/NEXUS-VR](https://github.com/philippe015/NEXUS-VR), branche `main`. Le pavillon 03 de Nexus City et la locomotion solo ont été validés sous Unreal Engine 5.9.0 sur Manjaro, en mode Jeu dans l’éditeur, sans casque. Aucun installateur Win64 n’a encore été construit. L’installation, le jeu empaqueté, la désinstallation, Quest 3 et SteamVR restent à tester.

## Préparer le poste

### Audit Windows du 28 novembre 2026

Le clone isolé du commit `f7963dc` dans le répertoire de compilation a servi à lire les en-têtes binaires de `NexusCity.umap` et `VRTest.umap`. Les deux paquets indiquent **5.9.0, CL 60738873, branche `++UE5+Release-5.9`** pour le moteur d’enregistrement et le moteur compatible. Le fichier `Build.version` du moteur Windows installé indique **5.8.4, CL 58902052**. Les cartes sont écartées du parcours 5.8.4 conformément aux [règles de compatibilité des paquets Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/versioning-of-assets-and-packages-in-unreal-engine). Cette vérification a été faite en lecture seule, sans chargement des cartes dans l’éditeur.

Turnkey a été exécuté avec `-command=VerifySdk -platform=Win64 -unattended -nocompile`. La commande s’est terminée avec un code zéro et un état Win64 **Invalid**, avec les champs `Current_Sdk` et `Current_AutoSdk` vides. L’inventaire a trouvé Visual Studio Build Tools **2019** uniquement, ainsi que Git, Git LFS et GitHub CLI. Inno Setup n’a été trouvé ni dans le PATH, ni dans les emplacements usuels et le registre. Le redistribuable Visual C++ x64 est présent dans le moteur 5.8.4. Vérifier sa présence dans le paquet fabriqué avec le moteur 5.9.0.

Sur Manjaro, relever la version, la provenance et les éventuels écarts locaux du moteur sans toucher aux sauvegardes du projet.

```bash
engine=/mnt/disque4/UnrealEngine/5.6
cat "$engine/Engine/Build/Build.version"
git -C "$engine" rev-parse HEAD
git -C "$engine" status --short
```

Si le moteur vient d’une distribution binaire, relever sa provenance dans le gestionnaire qui l’a installé. Chercher la distribution Windows 5.9.0 correspondant au relevé. Pour un moteur compilé ou une révision absente du Launcher, récupérer la révision source identifiée avec un compte Epic lié à GitHub et compiler son équivalent Windows, en reportant les modifications locales pertinentes relevées sur Manjaro. Utiliser `Setup.bat`, `GenerateProjectFiles.bat` et la cible `UnrealEditor Win64 Development`, avec les limites de compilation ci-dessous. Comparer les fichiers `Build.version` et vérifier le chargement réel des deux cartes dans un nouveau clone avant de fabriquer l’installateur. [Procédure Epic de compilation du moteur](https://dev.epicgames.com/documentation/unreal-engine/building-unreal-engine-from-source?lang=en-US)

Installer les outils C++ x86/x64 de Visual Studio 2022 17.14 et un SDK Windows accepté par le moteur 5.9.0 retenu, puis Inno Setup 6.3 ou plus récent. Vérifier la sélection finale avec le Turnkey et l’UnrealBuildTool de ce moteur. [Composants Visual Studio Build Tools](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools?view=vs-2022)

Lors de la seconde vérification, Inno Setup **6.7.3** était installé et `ISCC.exe` répondait. Visual Studio 2022 Community était installé, mais `vswhere` ne trouvait les composants C++ x86/x64 que dans Build Tools 2019 et le dossier des bibliothèques du SDK Windows était absent. Le chemin `D:\UnrealEngine\UE_5.9` était absent. Le manifeste Epic et le `Build.version` du moteur trouvé sous `D:\Epic Games\UE_5.8` indiquaient **5.8.4, CL 58902052**.

Après installation des composants, Visual Studio 2022 Community **17.14.37906.3** fournit MSVC v143 x64 (`cl.exe` **19.44.35230.0**). Le contrôle Turnkey sous **5.8.4**, exécuté avec le projet du clone isolé, sélectionne le SDK **10.0.22621.0** et retourne **Win64 Valid**. Une recherche sur le disque D: et dans les manifestes Epic n’a retrouvé aucun éditeur 5.9 Preview 2. La comparaison des changelists, le contrôle Win64 sous 5.9 et les essais des cartes restent en attente de ce moteur.

L’installation ultérieure dans `D:\UnrealEngine\UE_5.9` a donné le moteur **5.9.0, CL 60738873**, correspondant aux en-têtes des deux cartes. Turnkey 5.9 retourne **Win64 Valid** avec le SDK **10.0.26100.0**. La cible éditeur Win64 a été compilée depuis le clone isolé avec MSVC **14.44.35230** et une seule action.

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

Fermer Unreal Editor avant de compiler. Sur le poste de 16 Go, les scripts lancent une action UBT à la fois. Sous UE 5.9.0, UBT conserve l’exécuteur local UBA avec `-NoUBA`. Vérifier que l’exécution distante est désactivée et que les actions sont marquées `[NoUba]`. La cuisson a confirmé l’utilisation d’un seul travailleur de shaders et de Zen sous `D:\UnrealCache\Zen`. Surveiller RAM, CPU, GPU, températures, VRAM et espace disque. Si l’éditeur était ouvert pour Codex, le relancer après la compilation avec `-ModelContextProtocolStartServer -ModelContextProtocolPort=8000` et vérifier que le MCP du bon projet répond.

Sur ce poste, les variables utilisateur `UE-LocalDataCachePath` et `UE-ZenDataPath` pointent respectivement vers `D:\UnrealCache\DDC` et `D:\UnrealCache\Zen`. Relancer les outils ouverts avant ce réglage et contrôler le chemin réellement utilisé dans les premières lignes `LogZenServiceInstance` et `LogDerivedDataCache` du journal Unreal. Le fichier d’échange Windows reste géré automatiquement.

```powershell
.\Scripts\Build-WindowsInstaller.ps1 -EngineRoot $engine
```

Le script appelle Unreal Automation Tool pour construire et cuire `VRTest` et `NexusCity`, puis Inno Setup pour fabriquer `NEXUS-VR-Setup.exe`. La génération échoue si le paquet Win64 ne contient pas `Engine\Extras\Redist\en-us\vc_redist.x64.exe`. Inno installe ce redistribuable Visual C++ inclus. Conserver le dossier de sortie affiché par le script, le SHA-256, le fichier `build-info.json` et les journaux locaux. Ne pas ajouter à Git les binaires, caches, journaux, identifiants ou sauvegardes.

## Tester puis publier

Sur l’Acer Nitro AN515-58 (Windows 11 x64, RTX 4060 Laptop), l’installateur issu de `b6d85f6` a installé le jeu dans un dossier de recette, créé les raccourcis et invoqué le redistribuable inclus. Le redistribuable a retourné 1638, une autre version étant déjà présente. Nexus City et VRTest ont atteint la fin du chargement en D3D12 sans casque, puis la désinstallation a retiré le jeu et les raccourcis. Quatre matériaux instanciés de Nexus City ont utilisé le matériau par défaut. La recette hors ligne sur une machine sans outils de développement, les commandes et le parcours complet du pavillon 03 restent à valider.

Le paquet suivant (`811db5f`) active l’usage Instanced Static Meshes pour les onze matériaux concernés dans Nexus City. Sa cuisson Win64 a réussi et ses journaux de jeu en D3D12 ne montrent plus l’avertissement de remplacement de matériau. Les captures montrent Nexus City, VRTest et l’intérieur éclairé du pavillon 03 depuis son entrée. Le point de vue du pavillon a été positionné avec une commande de diagnostic. L’installateur corrigé a été produit séparément et son SHA-256 vérifié. Le 28 novembre 2026, l’utilisateur a confirmé l’installation et le parcours clavier sur l’Acer Nitro. La recette hors ligne sur un Windows 11 sans outils de développement reste à effectuer avec cet installateur. [Rapport de validation](VALIDATION-016.md)

1. Vérifier l’empreinte avec `Get-FileHash -Algorithm SHA256 -LiteralPath <chemin-exe>` et la comparer à `SHA256SUMS.txt`.
2. Sur Windows 11 x64 propre, tester l’installation hors ligne, lancer **Nexus City - Desktop** depuis le raccourci et vérifier le pavillon 03, ZQSD, la souris, la saisie et la locomotion solo. Fermer le jeu, désinstaller, vérifier le retrait du programme et des raccourcis ainsi que la conservation des sauvegardes utilisateur.
3. Effectuer séparément la [recette Quest 3 et OpenXR](INSTALLATION-WINDOWS.md#recette-quest-3-et-openxr) avec Meta Quest Link puis SteamVR. Consigner les versions et résultats réels. Les tests sans casque ne valident pas les deux runtimes.
4. Après les trois tests Windows sans casque réussis, vérifier que le commit de fabrication est publié sur `main`, puis créer la préversion avec le script ci-dessous. Si le tag existe déjà, vérifier la release et ne pas écraser les fichiers.

```powershell
gh auth status
.\Scripts\Publish-WindowsInstaller.ps1 -Output '<dossier-de-sortie>' -Tag v0.1.6-windows-test.1 -DesktopTestPassed
```

Vérifier la présence de l’installateur et de son SHA-256 dans GitHub Releases. Mettre ensuite à jour le README, la feuille de route et le site dans `docs/` avec le lien de téléchargement réel et les essais effectués. Publier les corrections par des commits explicatifs en français avec un push ordinaire. Si un test échoue, conserver les preuves et corriger avant de publier la préversion.
