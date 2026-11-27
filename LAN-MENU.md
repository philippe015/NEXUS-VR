# v0.1.3-dev — Menu et découverte LAN

Le code est expérimental et n'a pas été compilé. Le service OnlineSubsystemNull est prévu pour les parties LAN de confiance, pas pour une utilisation sur Internet.

## Préparation
Compiler le projet UE 5.6 et relancer Scripts/setup_vr_test.py dans l'éditeur pour ajouter IA_Menu au contexte existant. Le script conserve les maps existantes : si VRTest n'a qu'un PlayerStart, en ajouter un second, éloigné du premier et au-dessus du sol. Vérifier le profil Oculus Touch dans IMC_NexusVR, puis redémarrer l'éditeur et reconstruire le package Windows Development. Utiliser le même build sur les deux PC.

## Menu VR
Dans la salle de test, bouton B droit pour ouvrir/fermer le menu textuel 3D. Clavier M en secours. Stick droit gauche/droite pour changer de ligne, A pour confirmer. Fermer puis rouvrir si le panneau n'est plus en face. Pendant l'ouverture, la rotation et la téléportation sont affectées au menu et le déplacement fluide est suspendu ; les objets tenus sont relâchés.

- SOLO / QUITTER PARTIE : ferme la session locale, revient au niveau solo (l'hôte qui quitte interrompt la partie ; pas de migration).
- HEBERGER LAN : crée une session annoncée sur le LAN puis ouvre VRTest en listen server.
- RECHERCHER LAN : depuis le solo, lance une recherche et filtre les résultats compatibles v0.1.3-dev, avec place libre. Jusqu'à cinq résultats sont affichés par ping croissant.
- REJOINDRE : choisir une ligne du résultat et confirmer ; le sous-système résout l'adresse et lance ClientTravel.
- FERMER MENU : reprend les contrôles VR.

Le menu affiche le nom PlayerState du joueur et son ping en ms ; les résultats affichent le nom d'hôte fourni par le service et la latence de découverte. Les noms personnalisés, comptes et invitations ne sont pas encore disponibles. Le ping d'un joueur local peut être nul.

## Essais
Vérifier découverte, création, connexion, capacité de deux joueurs, retour solo et nouvelle recherche. Tester également aucun résultat, session complète, version différente, rupture réseau et échec d'ouverture de niveau. Après une erreur de voyage non récupérée, relancer le jeu ; la gestion automatique de ces erreurs reste à développer. Les scripts IPv4 directs v0.1.2 restent une alternative mais une partie lancée directement par ?listen sans CreateSession ne sera pas annoncée par le navigateur.

Sur le LAN, limiter les autorisations du pare-feu Windows au réseau privé pour le jeu et les échanges LAN du sous-système. Ne pas ouvrir de ports vers Internet ni désactiver le pare-feu. Le service Null ne fournit pas d'identité vérifiée, de chiffrement ou de traversée NAT. Le tri par ping est une aide manuelle, pas encore la sélection intelligente d'un hôte en fonction de sa charge.

Prochain jalon : mesurer charge CPU, temps de trame, latence et stabilité avant toute sélection automatique ; étudier un service d'identification et de relais pour Internet.
