# NDN v0.1.4-dev — sélection d'hôte et admission

Sources Unreal non compilées. Module de score C++17 indépendant testé : 17 assertions réussies avec GCC 14.2.0, sur les fichiers correspondant aux blobs Git 9dda9573d20ebcb67057c9a3d187245a605ce062 et 674986ae35cede11d9244ebd705b859da7e75aa0.

## Mesures et décision
- Chaque joueur local échantillonne l'intervalle réel entre ticks (horloge monotone). Fenêtre de 5 s ; P95 des intervalles, plafonnés à 1000 ms. Ce n'est ni un temps GPU mesuré, ni le temps de rendu OpenXR, ni une mesure de reprojection. Les valeurs très faibles en nombre sont traitées comme une surcharge si au moins un échantillon existe.
- RAM physique disponible issue de FPlatformMemory, en GiB ; pas de VRAM ni de taux CPU/GPU séparés.
- Ping obtenu via le navigateur LAN, pas une mesure complète des pertes, de la gigue ou du débit montant.
- Score 0–100 : 45 % latence (0 à 150 ms), 40 % P95 (11 à 22 ms), 15 % RAM disponible (0 à 4 GiB), chaque sous-score borné. Candidat non classé si mesure manquante, ping invalide ou hôte bloqué. Pondérations expérimentales.
- Les mesures de l'hôte sont annoncées via les paramètres de session LAN, actualisation visée toutes les 5 s. Les annonces sont déclaratives et non authentifiées. Les résultats doivent être recherchés à nouveau après 30 s.
- Menu VR : mesures locales, score des candidats, tri décroissant puis ping. Rechercher LAN, puis choisir une ligne ou REJOINDRE MEILLEUR HOTE. Le choix sélectionne une partie déjà hébergée volontairement, il ne déclenche pas une élection entre tous les PC ni une migration.

## Protection
Pour créer une session depuis le menu, attendre une première mesure valide. Refus si P95 >= 22 ms ou RAM libre < 1 GiB. Après blocage, reprendre les admissions lorsque P95 <= 17 ms et RAM >= 2 GiB. Les seuils sont des heuristiques, pas une garantie de 72 Hz ; une fenêtre à 72 Hz correspond à 13,89 ms par trame. En cas de mesure invalide, conserver l'état de blocage antérieur. La création exige des mesures valides ; le démarrage d'un nouveau niveau réinitialise les mesures. Le GameMode refuse les nouvelles connexions en surcharge connue ; les joueurs connectés ne sont pas expulsés. Pas de réduction automatique de la qualité graphique.

## Validation
Depuis la racine, hors Unreal :
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/host_policy_test.cpp -o host_policy_test
./host_policy_test
```
Puis compiler UE 5.6 sous Windows et suivre LAN-MENU.md avec le même build v0.1.4-dev sur les PC. Attendre au moins une fenêtre de mesure, vérifier annonces et classement, absence de données, résultats périmés, hôte surchargé, retour à la normale et refus PreLogin. Pour comparer plusieurs hôtes il faut plusieurs parties disponibles ; deux PC suffisent pour le premier test de connexion mais pas pour comparer deux hôtes depuis un troisième client. Les mesures et l'intégration réseau doivent être validées sur matériel réel. Ne pas exposer le prototype à Internet.

Prochaine étape : mesure réelle de la gigue/pertes, débit montant et CPU/GPU, élection consensuelle avant partie et migration avec sauvegarde/restauration.
