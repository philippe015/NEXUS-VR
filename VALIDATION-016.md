# Validation technique de NEXUS VR v0.1.6-dev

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

La compilation du paquet Windows 11 et les essais OpenXR avec Quest 3 restent à réaliser.
