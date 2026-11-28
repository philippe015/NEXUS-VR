# Validation technique de NEXUS VR v0.1.6-dev

## Validation utilisateur sous Windows 11 — 28 novembre 2026

L’utilisateur a confirmé **11 essais réussis sur son Acer Nitro AN515-58 sous Windows 11 x64**, en mode bureau sans casque, avec l’installateur corrigé issu du commit `811db5f`.

| Essai réel | Résultat signalé |
|---|---|
| Installation du nouvel EXE | Réussie |
| Démarrage de Nexus City | Réussi |
| Déplacements ZQSD | Réussis |
| Orientation à la souris | Réussie |
| Course | Réussie |
| Saut | Réussi |
| Accroupissement | Réussi |
| Saisie des objets | Réussie |
| Entrée dans le pavillon 03 | Réussie |
| Textures et éclairages | Vérifiés |
| Stabilité pendant ce parcours | Aucun blocage observé |

SHA-256 de l’installateur vérifié localement : `f546ba2f7cdfcff207817c19726140f88abed76e9a28bb5541f97519acce14de`.

La [recette hors ligne sur Windows 11 sans Unreal Engine ni Visual Studio](INSTALLATION-WINDOWS.md#recette-hors-ligne-et-clavier-azerty) reste à réaliser avant la publication de `v0.1.6-windows-test.1`. Les [essais Meta Quest 3 avec Meta Quest Link et SteamVR](INSTALLATION-WINDOWS.md#recette-quest-3-et-openxr) restent à réaliser séparément.

## Contrôle de l’environnement pour la recette hors ligne

L’Acer Nitro AN515-58 exécute **Windows 11 Famille 26H2**, build **26300.10075**. Un hyperviseur est actif et la fonctionnalité `VirtualMachinePlatform` est activée. L’inventaire Windows ne propose pas `Containers-DisposableClientVM` et aucun client Windows Sandbox n’a été détecté. Cette édition ne prend pas en charge Windows Sandbox. [Éditions prises en charge par Microsoft](https://learn.microsoft.com/en-us/windows/security/threat-protection/windows-sandbox/windows-sandbox-overview)

Le fichier d’échange est géré automatiquement (19 634 Mio alloués lors du contrôle). Aucun environnement isolé n’a démarré. Le redistribuable Visual C++, les raccourcis, les deux cartes, le rendu D3D12 et la désinstallation **restent à vérifier sur un Windows propre**. Les essais OpenXR avec Meta Quest Link et SteamVR restent à réaliser sur le casque.

## Validation antérieure dans l’éditeur Linux

Le 28 novembre 2026, le projet principal a compilé sous Unreal Engine 5.9.0 sur Manjaro Linux avec la cible `NexusVREditor Linux Development`. L’éditeur était fermé. UnrealBuildTool a confirmé la limite de deux tâches et marqué les quatre actions `[NoUba]` avec `-MaxParallelActions=2 -NoUBA -NoUBALocal`. Après relance, MCP a renvoyé `/Game/NexusVR/Maps/NexusCity` et le journal a confirmé deux travailleurs de shaders.

## Parcours validés

| Essai | Résultat dans l’éditeur Linux sans casque |
|---|---|
| Pavillon 03 | Entrée franchie au clavier depuis le trottoir. Les 21 instances, la lumière intérieure et le matériau bois ont été vérifiés après redémarrage. |
| Rendu Vulkan | Niveau chargé avec zéro erreur et zéro avertissement au contrôle de carte. Aucun échec de compilation de matériau sur le cycle testé. |
| Marche et course en solo | Vitesse mesurée de 160 cm/s en marche et 340 cm/s avec Maj gauche, sur une portion dégagée. |
| Saut et accroupissement | Élévation d’environ 90 cm. La demi-hauteur de la capsule est passée de 88 à 40 cm avant de revenir à 88 cm au relâchement. |
| Sélection d’hôte | Les assertions C++ de `host_policy_test` ont réussi. Les sessions LAN et la migration n’ont pas été testées dans ce lot. |

## Stabilité

Pendant la compilation, la RAM disponible est restée au-dessus de 39 Gio. Les essais Vulkan ont utilisé une RTX 2060 SUPER avec un plafond de 30 i/s. La VRAM a atteint 1 705 Mio et la température maximale relevée était de 54,22 °C. L’échantillonnage de ce parcours ne valide pas les objectifs 72 ou 90 Hz en VR.

Une tentative antérieure de changement de carte a arrêté l’éditeur. Le journal Unreal a identifié une référence Python qui retenait le paquet de l’ancien niveau pendant son nettoyage. La procédure de reprise sépare désormais la sauvegarde du changement de carte et ouvre directement Nexus City au redémarrage.
