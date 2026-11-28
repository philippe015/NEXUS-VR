# Développement de NEXUS VR

- Le moteur cible est Unreal Engine 5.9.0. Sur la station Manjaro, vérifier `Engine/Build/Build.version` sous `/mnt/disque4/UnrealEngine/5.6`. Garder les parcours Windows 11 x64, OpenXR et Quest 3 dans le périmètre de validation.
- Travailler par étapes reproductibles. Vérifier le niveau et le projet actifs via MCP avant de modifier des ressources. Faire une copie des cartes avant les interventions risquées, préserver les sauvegardes et demander confirmation avant toute opération destructive.
- Compiler avec l’éditeur fermé. Sur Windows avec 16 Go de RAM, utiliser `-MaxParallelActions=1 -NoUBA -NoUBALocal`. Sous Unreal Engine 5.9.0, UBT peut conserver l’exécuteur local UBA avec `-NoUBA`. Sur ce parcours Windows, cet exécuteur est autorisé avec l’interception et l’exécution distante désactivées. Vérifier les options et le journal UBT. Plafonner les travailleurs de shaders, surveiller RAM, CPU, GPU, températures, VRAM et espace disque, et arrêter proprement la fabrication en cas de saturation. Exécuter les tâches lourdes successivement.
- Après une fermeture pour compilation, redémarrer l’éditeur avec `-ModelContextProtocolStartServer -ModelContextProtocolPort=8000`. Vérifier d’abord si une instance du bon projet répond déjà. Confirmer la reconnexion MCP et le niveau actif.
- Lors d’un changement de carte via MCP, terminer l’appel d’inspection ou de sauvegarde avant de charger la carte suivante. Une référence Python à un paquet de l’ancien niveau peut empêcher son nettoyage et provoquer l’arrêt de l’éditeur.
- Tester le parcours réel. Documenter la plateforme, le mode, le matériel et les limites. Les essais Linux sans casque ne valident ni le paquet Windows, ni le casque, ni le LAN. Mesurer les temps de trame réels avant d’annoncer 72 ou 90 Hz.
- Pour chaque étape validée, actualiser le README, la feuille de route et le site GitHub Pages dans `docs/`. Publier les captures réelles et un commit explicatif en français avec un push ordinaire. Vérifier les fichiers indexés. Garder hors de Git les identifiants, données personnelles, binaires compilés, caches, journaux et sauvegardes locales.

Auteur du projet : Philou Cyberpunk.
