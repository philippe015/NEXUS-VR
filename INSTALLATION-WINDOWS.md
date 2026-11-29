# NEXUS VR v0.1.6 — préversion Windows 11 x64

**Statut** — Installateur Win64 corrigé fabriqué avec Unreal Engine 5.9.0 (CL 60738873). L’utilisateur a validé l’installation, les commandes AZERTY et Nexus City sur son Acer Nitro. La recette sur un Windows 11 sans outils de développement reste à réaliser. [Résultats du 28 novembre 2026](VALIDATION-016.md)

## Fabrication (sur une machine Windows, pas Manjaro)

Les préversions numérotées et leurs critères sont décrits dans [PROGRAMME-TESTEURS.md](PROGRAMME-TESTEURS.md). Le build v0.1.6 cible `main`; le build VR v0.1.7 cible `vr-0.1.7`.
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

### Recette hors ligne et clavier AZERTY

Préparer un PC ou une VM Windows 11 x64 sans Unreal Engine ni outils de développement, avec un affichage compatible D3D12. Copier ensemble l’installateur, `SHA256SUMS.txt` et `build-info.json`, vérifier l’empreinte, puis déconnecter le réseau avant l’installation. Relever le modèle du GPU, la version de Windows et le code retour du redistribuable Visual C++ inclus.

Pour le candidat `811db5f`, la commande suivante vérifie le fichier copié avant de lancer la recette.

```powershell
$expected = 'f546ba2f7cdfcff207817c19726140f88abed76e9a28bb5541f97519acce14de'
if ((Get-FileHash -LiteralPath '.\NEXUS-VR-Setup.exe' -Algorithm SHA256).Hash -ne $expected) {
    throw 'Empreinte SHA-256 incorrecte.'
}
```

Noter le résultat distinct de l’installation, du lancement depuis le raccourci et de la désinstallation, et conserver les journaux de ces opérations. La recette est à faire avec le réseau coupé jusqu’à la fin.

Sur une édition compatible, configurer Windows Sandbox avec le réseau désactivé et le GPU virtualisé si disponible. Partager uniquement le dossier de transfert en lecture seule et prévoir un dossier distinct pour récupérer les preuves avant la fermeture de l’environnement. Sur un PC propre ou une autre VM Windows 11, appliquer la même recette avec le réseau déconnecté. [Configuration Windows Sandbox](https://learn.microsoft.com/en-us/windows/security/application-security/application-isolation/windows-sandbox/windows-sandbox-configure-using-wsb-file)

Relever la version du redistribuable Visual C++ x64 avant et après l’installation et son code de sortie dans le journal Inno Setup. Vérifier les raccourcis **Nexus City - Desktop** et **VRTest - OpenXR**. Pour vérifier le rendu de VRTest sans casque, lancer aussi `NexusVR.exe /Game/NexusVR/Maps/VRTest -nohmd` depuis le dossier installé. Conserver une capture et le journal de chaque chargement. Si D3D12 échoue, relever l’adaptateur détecté et l’erreur du journal. En cas de limitation du GPU virtualisé, reporter la vérification du rendu sur un poste propre doté d’un GPU compatible.

Ouvrir **Nexus City - Desktop** depuis le menu Démarrer. Sélectionner le clavier français AZERTY dans Windows. Vérifier Z et S pour avancer et reculer, Q et D pour se déplacer latéralement, la souris pour orienter la vue, le clic gauche maintenu pour saisir puis relâcher un module, Maj gauche pour courir, Espace pour sauter et Ctrl gauche pour s’accroupir. Entrer à pied dans le pavillon 03 depuis le trottoir nord. Contrôler les surfaces en béton et titane et les accents cyan et ambre à l’extérieur et à l’intérieur. Fermer le jeu, désinstaller et vérifier le retrait du jeu et des raccourcis ainsi que la conservation des sauvegardes.

## Lanceur Windows v0.1.7

**Nexus City - VR** ouvre le lanceur avec Nexus City présélectionnée. **VRTest - OpenXR** présélectionne VRTest. Choisir ensuite SteamVR ou Meta Quest Link. **Nexus City - Desktop** lance la ville avec `-nohmd`. La préversion v0.1.7 a ses propres dossiers d’installation et de données.

Le lanceur affiche le manifeste choisi par `XR_RUNTIME_JSON` ou par `HKLM\SOFTWARE\Khronos\OpenXR\1\ActiveRuntime` dans la vue 64 bits. Il consulte cette configuration en lecture seule. La présence d’un processus SteamVR ou Meta indique que le logiciel tourne. Le jeu vérifie ensuite la disponibilité du casque et l’activation du rendu stéréo. Après un échec, fermer le jeu, corriger la connexion ou sélectionner manuellement le runtime voulu dans son application, puis relancer avec le même bouton.

Pour reproduire le défaut sur la v0.1.6, relever la cible et les arguments du raccourci, la ligne de commande du jeu, le manifeste 64 bits et l’éventuelle surcharge `XR_RUNTIME_JSON`. Relever les lignes `LogOpenXR*`, les codes `XR_ERROR_*` et les messages D3D12 dans le journal. Noter si la fenêtre du jeu est visible, si le runtime détecte le Quest et si le casque reçoit une image dans les deux yeux.

1. Vérifier l’installation côte à côte et les raccourcis. Lancer Nexus City en mode PC et vérifier la carte et les commandes AZERTY.
2. Choisir SteamVR avec Meta configuré, puis l’inverse. Vérifier que le lanceur affiche le runtime trouvé et que la valeur du registre reste identique.
3. Essayer le bon runtime avec le casque déconnecté. Vérifier le message d’échec, le journal local et l’incident dans le TEST CENTER si le jeu atteint le collecteur. Un arrêt avant le collecteur laisse le journal local comme preuve. Garder les envois automatiques désactivés pendant cette recette.
4. Avec le Quest 3 connecté, essayer VRTest et Nexus City avec chacun des deux runtimes. Relever le runtime indiqué au démarrage et le marqueur `NEXUS_OPENXR_READY`. Vérifier l’image dans chaque œil et le suivi. Consigner les résultats par runtime, avec le commit et le SHA-256 de l’installateur.
5. Fermer le jeu et relancer un autre mode depuis le lanceur.

## Recette Quest 3 et OpenXR

Ces essais se font avec le paquet installé sur le PC Windows. Ils complètent la recette sans casque et disposent de leurs propres résultats.

Pour chaque passage, relever le SHA-256 du paquet, la version du runtime OpenXR actif, la version de SteamVR le cas échéant et le mode de connexion du Quest 3. Vérifier le runtime actif avant chaque lancement, puis confirmer sa sélection dans le journal de VRTest. État des deux passages PCVR pour `811db5f` : à réaliser.

1. Connecter le Quest 3 via Quest Link ou Air Link, préparer les contrôleurs et relever le runtime OpenXR actif dans le journal du jeu.
2. Lancer **VRTest – OpenXR** depuis le menu Démarrer. Vérifier le rendu dans les deux yeux, le suivi de la tête et des mains et la hauteur au sol. En cas d’écran noir, conserver le journal et le résultat observé pour chaque œil.
3. Vérifier chaque main séparément avec les grips. Saisir, déplacer et relâcher un objet, puis tester la téléportation et la rotation par crans. Vérifier que le jeu reste utilisable après avoir quitté puis repris la vue casque.
4. Refaire le parcours avec SteamVR comme runtime OpenXR actif, dans une session de jeu distincte. Consigner séparément les résultats Meta Quest Link et SteamVR avec la version du runtime, le mode de connexion et le commit du paquet.
5. Après fermeture du mode VR, relancer **Nexus City – Desktop** et vérifier les commandes AZERTY. Le contrôle des performances et du réseau fait l’objet d’essais distincts.

## Publication v0.1.6 après recettes desktop et hors ligne réussies
```powershell
gh auth login
.\Scripts\Publish-WindowsInstaller.ps1 -Output "CHEMIN_DU_DOSSIER_DE_SORTIE" -Version 0.1.6 -DesktopTestPassed -OfflineTestPassed
```
Le dossier est affiché par le script de fabrication. Le script vérifie les hachages et que le commit de construction est publié sur main; il crée une préversion GitHub avec les trois fichiers. Ne pas utiliser -DesktopTestPassed sans avoir réalisé les essais. Ne pas réutiliser une étiquette existante; pour une nouvelle tentative validée passer -Tag v0.1.6-windows-test.2. Les fonctions VR, Quest 3, LAN et performances restent à valider séparément. Pour v0.1.7, sélectionner `-Version 0.1.7 -CppBuildPassed -PackagedSmokeTestPassed` après tests réels, comme décrit dans le programme de test.

[Releases](https://github.com/philippe015/NEXUS-VR/releases) · [Matrice de validation](VALIDATION-WINDOWS.md)
